#include "CatalogService.h"

#include "../core/Errors.h"
#include "../core/Util.h"
#include "Validation.h"

Category CatalogService::category(long long id) {
    auto c = repo_.categoryById(id);
    if (!c) throw notFound("Category not found.");
    return *c;
}

Category CatalogService::createCategory(const Json& body) {
    Category c;
    c.name = validate::text(body, "name", "Category name", 80);
    c.description = validate::text(body, "description", "Description", 255, false);
    if (repo_.categoryNameTaken(c.name, 0)) throw conflict("A category named '" + c.name + "' already exists.");
    long long id = repo_.insertCategory(c, util::nowTimestamp());
    return category(id);
}

Category CatalogService::updateCategory(long long id, const Json& body) {
    Category c = category(id);
    c.name = validate::text(body, "name", "Category name", 80);
    c.description = validate::text(body, "description", "Description", 255, false);
    if (repo_.categoryNameTaken(c.name, id)) throw conflict("A category named '" + c.name + "' already exists.");
    repo_.updateCategory(c);
    return category(id);
}

void CatalogService::deleteCategory(long long id) {
    category(id);
    // archived products still point at the category, so count every product, not just active ones
    try {
        repo_.removeCategory(id);
    } catch (const DbError&) {
        throw conflict("This category still has products (including archived ones). Move them first, then delete it.");
    }
}

std::vector<Supplier> CatalogService::suppliers(const std::string& search, const std::string& status) {
    return repo_.suppliers(util::trim(search), status);
}

Supplier CatalogService::supplier(long long id) {
    auto s = repo_.supplierById(id);
    if (!s) throw notFound("Supplier not found.");
    return *s;
}

Supplier CatalogService::readSupplier(const Json& body, long long id) {
    Supplier s;
    s.id = id;
    s.name = validate::text(body, "name", "Supplier name", 120);
    s.contactPerson = validate::text(body, "contact_person", "Contact person", 100, false);
    s.phone = validate::text(body, "phone", "Contact number", 40, false);
    s.email = validate::text(body, "email", "Email address", 120, false);
    if (!s.email.empty() && (s.email.find('@') == std::string::npos || s.email.find(' ') != std::string::npos))
        throw badRequest("Email address does not look right.");
    s.address = validate::text(body, "address", "Business address", 255, false);
    s.status = body.at("status").str("active");
    if (s.status != "active" && s.status != "inactive") throw badRequest("Invalid supplier status.");
    if (repo_.supplierNameTaken(s.name, id)) throw conflict("A supplier named '" + s.name + "' already exists.");
    return s;
}

Supplier CatalogService::createSupplier(const Json& body) {
    Supplier s = readSupplier(body, 0);
    long long id = repo_.insertSupplier(s, util::nowTimestamp());
    return supplier(id);
}

Supplier CatalogService::updateSupplier(long long id, const Json& body) {
    supplier(id);
    Supplier s = readSupplier(body, id);
    repo_.updateSupplier(s);
    return supplier(id);
}

void CatalogService::deleteSupplier(long long id) {
    Supplier s = supplier(id);
    if (s.productCount > 0)
        throw conflict("This supplier still has products. Mark it as inactive instead, or reassign the products.");
    repo_.removeSupplier(id);
}
