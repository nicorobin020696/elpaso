#pragma once

#include <optional>
#include <string>
#include <vector>

#include "../db/Database.h"
#include "../models/Models.h"

// Categories and suppliers: the two small lookup tables products point at.
class CatalogRepository {
public:
    explicit CatalogRepository(Database& db) : db_(db) {}

    // categories
    std::vector<Category> categories();
    std::optional<Category> categoryById(long long id);
    bool categoryNameTaken(const std::string& name, long long exceptId);
    long long insertCategory(const Category& c, const std::string& createdAt);
    void updateCategory(const Category& c);
    void removeCategory(long long id);

    // suppliers
    std::vector<Supplier> suppliers(const std::string& search, const std::string& status);
    std::optional<Supplier> supplierById(long long id);
    bool supplierNameTaken(const std::string& name, long long exceptId);
    long long insertSupplier(const Supplier& s, const std::string& registeredAt);
    void updateSupplier(const Supplier& s);
    void removeSupplier(long long id);

private:
    Database& db_;
};
