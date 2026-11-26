#include "SalesService.h"

#include <algorithm>
#include <map>

#include "../core/Errors.h"
#include "../core/Util.h"
#include "Validation.h"

CheckoutRequest SalesService::parseRequest(const Json& body) {
    CheckoutRequest req;
    const Json& items = body.at("items");
    if (!items.isArray() || items.size() == 0) throw badRequest("Add at least one product to the sale.");
    if (items.size() > 100) throw badRequest("Too many lines in one sale.");

    for (const auto& it : items.items()) {
        long long pid = validate::whole(it, "product_id", "Product", 1, 2000000000LL);
        long long qty = validate::whole(it, "quantity", "Quantity", 1, 100000);
        req.lines.emplace_back(pid, qty);
    }
    req.paymentMethod = body.at("payment_method").str("Cash");
    req.notes = validate::text(body, "notes", "Notes", 255, false);

    const Json& rec = body.at("amount_received");
    if (!rec.isNull() && !(rec.isString() && util::trim(rec.str()).empty()))
        req.receivedCents = validate::money(body, "amount_received", "Amount received");
    return req;
}

Sale SalesService::checkout(const AuthUser& actor, const CheckoutRequest& req) {
    if (req.paymentMethod != "Cash" && req.paymentMethod != "Card" && req.paymentMethod != "Other")
        throw badRequest("Choose a payment method.");
    if (req.lines.empty()) throw badRequest("Add at least one product to the sale.");

    // merge duplicate lines so the stock check sees the real total per product
    std::map<long long, long long> wanted;
    std::vector<long long> order;
    for (const auto& line : req.lines) {
        if (line.second <= 0) throw badRequest("Quantities must be greater than zero.");
        if (!wanted.count(line.first)) order.push_back(line.first);
        wanted[line.first] += line.second;
    }

    std::string now = util::nowTimestamp();
    std::string day = now.substr(0, 10);
    std::string dayKey;
    for (char c : day)
        if (c != '-') dayKey += c;

    DbTransaction tx(db_);

    Sale sale;
    sale.userId = actor.id;
    sale.paymentMethod = req.paymentMethod;
    sale.status = "completed";
    sale.notes = req.notes;

    for (long long pid : order) {
        auto product = products_.findById(pid);
        if (!product) throw badRequest("A product in this sale no longer exists.");
        if (product->status != "active") throw badRequest(product->name + " is archived and cannot be sold.");
        long long qty = wanted[pid];
        if (qty > product->quantity)
            throw badRequest("Not enough stock for " + product->name + ": " + std::to_string(product->quantity) +
                             " available, " + std::to_string(qty) + " requested.");

        SaleItem item;
        item.productId = pid;
        item.sku = product->sku;
        item.name = product->name;
        item.quantity = qty;
        item.unitCents = product->sellingCents;
        item.subtotalCents = product->sellingCents * qty;
        sale.totalCents += item.subtotalCents;
        sale.items.push_back(item);
    }

    if (req.paymentMethod == "Cash") {
        if (req.receivedCents < sale.totalCents)
            throw badRequest("The cash received (" + util::money(req.receivedCents) + ") is less than the total (" +
                             util::money(sale.totalCents) + ").");
        sale.receivedCents = req.receivedCents;
        sale.changeCents = req.receivedCents - sale.totalCents;
    } else {
        sale.receivedCents = sale.totalCents;
        sale.changeCents = 0;
    }

    std::string txnPrefix = settings_.get("transaction_prefix", "TXN") + "-" + dayKey + "-";
    sale.transactionNo = txnPrefix + util::padLeft(sales_.countForPrefix(txnPrefix) + 1, 4);

    sale.id = sales_.insertSale(sale, now);
    for (const auto& item : sale.items) {
        sales_.insertItem(sale.id, item);
        if (!products_.changeQuantity(item.productId, -item.quantity, now))
            throw conflict("Stock for " + item.name + " changed while saving the sale. Please try again.");
        auto after = products_.findById(item.productId);
        products_.addMovement(item.productId, actor.id, "sale", -item.quantity, after ? after->quantity : 0,
                              "Sale", sale.transactionNo, now);
    }

    std::string receiptNo = settings_.get("receipt_prefix", "RCP") + "-" + util::padLeft(sale.id, 6);
    sales_.insertReceipt(sale.id, receiptNo, now);
    tx.commit();

    return *sales_.findById(sale.id);
}

std::vector<Sale> SalesService::list(const AuthUser& actor, SaleFilter filter) {
    if (!actor.can("sales.view_all")) {
        if (!actor.can("sales.view_own")) throw forbidden("You do not have permission to view transactions.");
        filter.userId = actor.id;
    }
    return sales_.list(filter);
}

Sale SalesService::get(const AuthUser& actor, long long id) {
    auto s = sales_.findById(id);
    if (!s) throw notFound("Transaction not found.");
    if (!actor.can("sales.view_all")) {
        if (!actor.can("sales.view_own") || s->userId != actor.id) throw notFound("Transaction not found.");
    }
    return *s;
}

Sale SalesService::voidSale(const AuthUser& actor, long long id, const std::string& reasonIn) {
    std::string reason = util::trim(reasonIn);
    if (reason.size() < 3) throw badRequest("Please enter the reason for voiding this transaction.");
    if (reason.size() > 255) throw badRequest("The reason is too long.");

    auto sale = sales_.findById(id);
    if (!sale) throw notFound("Transaction not found.");
    if (sale->status != "completed") throw conflict("This transaction was already voided.");

    std::string now = util::nowTimestamp();
    DbTransaction tx(db_);
    for (const auto& item : sale->items) {
        products_.changeQuantity(item.productId, item.quantity, now);
        auto after = products_.findById(item.productId);
        products_.addMovement(item.productId, actor.id, "void_return", item.quantity, after ? after->quantity : 0,
                              "Voided: " + reason, sale->transactionNo, now);
    }
    sales_.markVoided(id, actor.id, reason, now);
    tx.commit();
    return *sales_.findById(id);
}

Json SalesService::companyInfo() {
    auto s = settings_.all();
    Json j = Json::object();
    for (const char* key : {"company_name", "company_address", "company_phone", "company_email", "company_website",
                            "tax_id", "currency_symbol", "receipt_footer"})
        j[key] = s.count(key) ? s[key] : "";
    return j;
}
