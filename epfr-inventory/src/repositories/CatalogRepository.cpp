#include "CatalogRepository.h"

namespace {

Category categoryFrom(const Row& r) {
    Category c;
    c.id = r.i64("id");
    c.name = r.str("name");
    c.description = r.str("description");
    c.createdAt = r.str("created_at");
    c.productCount = r.i64("product_count");
    return c;
}

Supplier supplierFrom(const Row& r) {
    Supplier s;
    s.id = r.i64("id");
    s.name = r.str("name");
    s.contactPerson = r.str("contact_person");
    s.phone = r.str("phone");
    s.email = r.str("email");
    s.address = r.str("address");
    s.status = r.str("status");
    s.registeredAt = r.str("registered_at");
    s.productCount = r.i64("product_count");
    return s;
}

const char* kCategorySelect =
    "SELECT c.id, c.name, c.description, c.created_at, "
    "(SELECT COUNT(*) FROM products p WHERE p.category_id = c.id AND p.status = 'active') AS product_count "
    "FROM categories c ";

const char* kSupplierSelect =
    "SELECT s.id, s.name, s.contact_person, s.phone, s.email, s.address, s.status, s.registered_at, "
    "(SELECT COUNT(*) FROM products p WHERE p.supplier_id = s.id AND p.status = 'active') AS product_count "
    "FROM suppliers s ";

}  // namespace

std::vector<Category> CatalogRepository::categories() {
    std::vector<Category> out;
    for (const auto& r : db_.query(std::string(kCategorySelect) + "ORDER BY c.name")) out.push_back(categoryFrom(r));
    return out;
}

std::optional<Category> CatalogRepository::categoryById(long long id) {
    auto rows = db_.query(std::string(kCategorySelect) + "WHERE c.id = ?", {id});
    if (rows.empty()) return std::nullopt;
    return categoryFrom(rows.front());
}

bool CatalogRepository::categoryNameTaken(const std::string& name, long long exceptId) {
    return db_.scalarInt("SELECT COUNT(*) AS v FROM categories WHERE LOWER(name) = LOWER(?) AND id <> ?",
                         {name, exceptId}) > 0;
}

long long CatalogRepository::insertCategory(const Category& c, const std::string& createdAt) {
    db_.execute("INSERT INTO categories (name, description, created_at) VALUES (?, ?, ?)",
                {c.name, c.description, createdAt});
    return db_.lastInsertId();
}

void CatalogRepository::updateCategory(const Category& c) {
    db_.execute("UPDATE categories SET name = ?, description = ? WHERE id = ?", {c.name, c.description, c.id});
}

void CatalogRepository::removeCategory(long long id) { db_.execute("DELETE FROM categories WHERE id = ?", {id}); }

std::vector<Supplier> CatalogRepository::suppliers(const std::string& search, const std::string& status) {
    std::string sql = std::string(kSupplierSelect) + "WHERE 1 = 1 ";
    Params p;
    if (!search.empty()) {
        sql += "AND (s.name LIKE ? OR s.contact_person LIKE ? OR s.email LIKE ?) ";
        std::string like = "%" + search + "%";
        p.push_back(like);
        p.push_back(like);
        p.push_back(like);
    }
    if (!status.empty()) {
        sql += "AND s.status = ? ";
        p.push_back(status);
    }
    sql += "ORDER BY s.name";
    std::vector<Supplier> out;
    for (const auto& r : db_.query(sql, p)) out.push_back(supplierFrom(r));
    return out;
}

std::optional<Supplier> CatalogRepository::supplierById(long long id) {
    auto rows = db_.query(std::string(kSupplierSelect) + "WHERE s.id = ?", {id});
    if (rows.empty()) return std::nullopt;
    return supplierFrom(rows.front());
}

bool CatalogRepository::supplierNameTaken(const std::string& name, long long exceptId) {
    return db_.scalarInt("SELECT COUNT(*) AS v FROM suppliers WHERE LOWER(name) = LOWER(?) AND id <> ?",
                         {name, exceptId}) > 0;
}

long long CatalogRepository::insertSupplier(const Supplier& s, const std::string& registeredAt) {
    db_.execute(
        "INSERT INTO suppliers (name, contact_person, phone, email, address, status, registered_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?)",
        {s.name, s.contactPerson, s.phone, s.email, s.address, s.status, registeredAt});
    return db_.lastInsertId();
}

void CatalogRepository::updateSupplier(const Supplier& s) {
    db_.execute(
        "UPDATE suppliers SET name = ?, contact_person = ?, phone = ?, email = ?, address = ?, status = ? WHERE id = ?",
        {s.name, s.contactPerson, s.phone, s.email, s.address, s.status, s.id});
}

void CatalogRepository::removeSupplier(long long id) { db_.execute("DELETE FROM suppliers WHERE id = ?", {id}); }
