#include "SaleRepository.h"

#include "../core/Util.h"

namespace {

const char* kSaleSelect =
    "SELECT s.id, s.transaction_no, r.receipt_no, s.user_id, u.full_name AS staff, s.payment_method, "
    "s.total_amount, s.amount_received, s.change_amount, s.status, s.notes, s.void_reason, vu.full_name AS voided_by_name, "
    "s.voided_at, s.created_at, "
    "(SELECT COALESCE(SUM(i.quantity), 0) FROM sale_items i WHERE i.sale_id = s.id) AS item_count "
    "FROM sales s JOIN users u ON u.id = s.user_id "
    "LEFT JOIN receipts r ON r.sale_id = s.id "
    "LEFT JOIN users vu ON vu.id = s.voided_by ";

}  // namespace

Sale SaleRepository::fromRow(const Row& r) {
    Sale s;
    s.id = r.i64("id");
    s.transactionNo = r.str("transaction_no");
    s.receiptNo = r.str("receipt_no");
    s.userId = r.i64("user_id");
    s.staffName = r.str("staff");
    s.paymentMethod = r.str("payment_method");
    s.totalCents = r.cents("total_amount");
    s.receivedCents = r.cents("amount_received");
    s.changeCents = r.cents("change_amount");
    s.status = r.str("status");
    s.notes = r.str("notes");
    s.voidReason = r.str("void_reason");
    s.voidedByName = r.str("voided_by_name");
    s.voidedAt = r.str("voided_at");
    s.createdAt = r.str("created_at");
    s.itemCount = r.i64("item_count");
    return s;
}

long long SaleRepository::countForPrefix(const std::string& transactionPrefix) {
    return db_.scalarInt("SELECT COUNT(*) AS v FROM sales WHERE transaction_no LIKE ?", {transactionPrefix + "%"});
}

long long SaleRepository::insertSale(const Sale& s, const std::string& createdAt) {
    db_.execute(
        "INSERT INTO sales (transaction_no, user_id, payment_method, total_amount, amount_received, change_amount, "
        "status, notes, created_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
        {s.transactionNo, s.userId, s.paymentMethod, util::fromCents(s.totalCents), util::fromCents(s.receivedCents),
         util::fromCents(s.changeCents), s.status, s.notes, createdAt});
    return db_.lastInsertId();
}

void SaleRepository::insertItem(long long saleId, const SaleItem& i) {
    db_.execute(
        "INSERT INTO sale_items (sale_id, product_id, product_sku, product_name, quantity, unit_price, subtotal) "
        "VALUES (?, ?, ?, ?, ?, ?, ?)",
        {saleId, i.productId, i.sku, i.name, i.quantity, util::fromCents(i.unitCents), util::fromCents(i.subtotalCents)});
}

void SaleRepository::insertReceipt(long long saleId, const std::string& receiptNo, const std::string& createdAt) {
    db_.execute("INSERT INTO receipts (sale_id, receipt_no, created_at) VALUES (?, ?, ?)",
                {saleId, receiptNo, createdAt});
}

void SaleRepository::markVoided(long long saleId, long long byUserId, const std::string& reason,
                                const std::string& when) {
    db_.execute("UPDATE sales SET status = 'voided', void_reason = ?, voided_by = ?, voided_at = ? WHERE id = ?",
                {reason, byUserId, when, saleId});
}

std::vector<Sale> SaleRepository::list(const SaleFilter& f) {
    std::string sql = std::string(kSaleSelect) + "WHERE 1 = 1 ";
    Params p;
    if (!f.from.empty()) {
        sql += "AND s.created_at >= ? ";
        p.push_back(f.from + " 00:00:00");
    }
    if (!f.to.empty()) {
        sql += "AND s.created_at < ? ";
        p.push_back(util::addDays(f.to, 1) + " 00:00:00");
    }
    if (!f.status.empty()) {
        sql += "AND s.status = ? ";
        p.push_back(f.status);
    }
    if (f.userId > 0) {
        sql += "AND s.user_id = ? ";
        p.push_back(f.userId);
    }
    if (!f.search.empty()) {
        sql +=
            "AND (s.transaction_no LIKE ? OR r.receipt_no LIKE ? OR u.full_name LIKE ? OR EXISTS "
            "(SELECT 1 FROM sale_items si WHERE si.sale_id = s.id AND si.product_name LIKE ?)) ";
        std::string like = "%" + f.search + "%";
        for (int i = 0; i < 4; ++i) p.push_back(like);
    }
    sql += "ORDER BY s.created_at DESC, s.id DESC LIMIT " + std::to_string(f.limit);

    std::vector<Sale> out;
    for (const auto& r : db_.query(sql, p)) out.push_back(fromRow(r));
    return out;
}

std::optional<Sale> SaleRepository::findById(long long id) {
    auto rows = db_.query(std::string(kSaleSelect) + "WHERE s.id = ?", {id});
    if (rows.empty()) return std::nullopt;
    Sale s = fromRow(rows.front());

    for (const auto& r : db_.query(
             "SELECT id, sale_id, product_id, product_sku, product_name, quantity, unit_price, subtotal "
             "FROM sale_items WHERE sale_id = ? ORDER BY id",
             {id})) {
        SaleItem it;
        it.id = r.i64("id");
        it.saleId = r.i64("sale_id");
        it.productId = r.i64("product_id");
        it.sku = r.str("product_sku");
        it.name = r.str("product_name");
        it.quantity = r.i64("quantity");
        it.unitCents = r.cents("unit_price");
        it.subtotalCents = r.cents("subtotal");
        s.items.push_back(it);
    }
    return s;
}

std::optional<Sale> SaleRepository::findByTransactionNo(const std::string& txn) {
    auto rows = db_.query("SELECT id FROM sales WHERE transaction_no = ?", {txn});
    if (rows.empty()) return std::nullopt;
    return findById(rows.front().i64("id"));
}
