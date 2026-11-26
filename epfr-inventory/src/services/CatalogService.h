#pragma once

#include <vector>

#include "../core/Json.h"
#include "../repositories/CatalogRepository.h"

class CatalogService {
public:
    explicit CatalogService(CatalogRepository& repo) : repo_(repo) {}

    std::vector<Category> categories() { return repo_.categories(); }
    Category category(long long id);
    Category createCategory(const Json& body);
    Category updateCategory(long long id, const Json& body);
    void deleteCategory(long long id);

    std::vector<Supplier> suppliers(const std::string& search, const std::string& status);
    Supplier supplier(long long id);
    Supplier createSupplier(const Json& body);
    Supplier updateSupplier(long long id, const Json& body);
    void deleteSupplier(long long id);

private:
    Supplier readSupplier(const Json& body, long long id);

    CatalogRepository& repo_;
};
