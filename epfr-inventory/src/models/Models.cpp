#include "Models.h"

#include "../core/Util.h"

std::string Product::stockStatus() const {
    if (quantity <= 0) return "out_of_stock";
    if (quantity <= minStock) return "low_stock";
    return "in_stock";
}

Json toJson(const User& u) {
    Json j = Json::object();
    j["id"] = u.id;
    j["username"] = u.username;
    j["full_name"] = u.fullName;
    j["email"] = u.email;
    j["role_id"] = u.roleId;
    j["role"] = u.roleCode;
    j["role_name"] = u.roleName;
    j["status"] = u.status;
    j["created_at"] = u.createdAt;
    j["last_login"] = u.lastLogin;
    return j;
}

Json toJson(const Category& c) {
    Json j = Json::object();
    j["id"] = c.id;
    j["name"] = c.name;
    j["description"] = c.description;
    j["created_at"] = c.createdAt;
    j["product_count"] = c.productCount;
    return j;
}

Json toJson(const Supplier& s) {
    Json j = Json::object();
    j["id"] = s.id;
    j["name"] = s.name;
    j["contact_person"] = s.contactPerson;
    j["phone"] = s.phone;
    j["email"] = s.email;
    j["address"] = s.address;
    j["status"] = s.status;
    j["registered_at"] = s.registeredAt;
    j["product_count"] = s.productCount;
    return j;
}

Json toJson(const Product& p, bool includeCost) {
    Json j = Json::object();
    j["id"] = p.id;
    j["sku"] = p.sku;
    j["name"] = p.name;
    j["category_id"] = p.categoryId;
    j["category"] = p.categoryName;
    if (p.supplierId > 0) j["supplier_id"] = p.supplierId;
    else j["supplier_id"] = nullptr;
    j["supplier"] = p.supplierName;
    j["description"] = p.description;
    j["image"] = p.image;
    if (includeCost) j["purchase_price"] = util::fromCents(p.purchaseCents);
    j["selling_price"] = util::fromCents(p.sellingCents);
    j["quantity"] = p.quantity;
    j["min_stock"] = p.minStock;
    j["unit"] = p.unit;
    j["status"] = p.status;
    j["stock_status"] = p.stockStatus();
    j["created_at"] = p.createdAt;
    j["updated_at"] = p.updatedAt;
    return j;
}

Json toJson(const StockMovement& m) {
    Json j = Json::object();
    j["id"] = m.id;
    j["product_id"] = m.productId;
    j["product_name"] = m.productName;
    j["sku"] = m.productSku;
    j["user"] = m.userName;
    j["type"] = m.type;
    j["change"] = m.change;
    j["after"] = m.after;
    j["reason"] = m.reason;
    j["reference"] = m.reference;
    j["created_at"] = m.createdAt;
    return j;
}

Json toJson(const SaleItem& i) {
    Json j = Json::object();
    j["product_id"] = i.productId;
    j["sku"] = i.sku;
    j["name"] = i.name;
    j["quantity"] = i.quantity;
    j["unit_price"] = util::fromCents(i.unitCents);
    j["subtotal"] = util::fromCents(i.subtotalCents);
    return j;
}

Json toJson(const Sale& s, bool withItems) {
    Json j = Json::object();
    j["id"] = s.id;
    j["transaction_no"] = s.transactionNo;
    j["receipt_no"] = s.receiptNo;
    j["staff"] = s.staffName;
    j["user_id"] = s.userId;
    j["payment_method"] = s.paymentMethod;
    j["total"] = util::fromCents(s.totalCents);
    j["amount_received"] = util::fromCents(s.receivedCents);
    j["change"] = util::fromCents(s.changeCents);
    j["status"] = s.status;
    j["notes"] = s.notes;
    j["void_reason"] = s.voidReason;
    j["voided_by"] = s.voidedByName;
    j["voided_at"] = s.voidedAt;
    j["created_at"] = s.createdAt;
    j["item_count"] = s.itemCount;
    if (withItems) {
        Json items = Json::array();
        for (const auto& it : s.items) items.push(toJson(it));
        j["items"] = items;
    }
    return j;
}
