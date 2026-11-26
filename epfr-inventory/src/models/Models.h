#pragma once

#include <string>
#include <vector>

#include "../core/Json.h"

// All money values are kept in cents inside the app and only turned into
// decimals when they leave through JSON / CSV.

struct User {
    long long id = 0;
    std::string username, fullName, email, passwordHash;
    long long roleId = 0;
    std::string roleCode, roleName, status, createdAt, lastLogin;
};

struct Category {
    long long id = 0;
    std::string name, description, createdAt;
    long long productCount = 0;
};

struct Supplier {
    long long id = 0;
    std::string name, contactPerson, phone, email, address, status, registeredAt;
    long long productCount = 0;
};

struct Product {
    long long id = 0;
    std::string sku, name;
    long long categoryId = 0;
    std::string categoryName;
    long long supplierId = 0;  // 0 = none
    std::string supplierName;
    std::string description, image;
    long long purchaseCents = 0, sellingCents = 0;
    long long quantity = 0, minStock = 0;
    std::string unit, status, createdAt, updatedAt;

    std::string stockStatus() const;  // in_stock / low_stock / out_of_stock
};

struct StockMovement {
    long long id = 0, productId = 0, userId = 0;
    std::string productName, productSku, userName;
    std::string type;
    long long change = 0, after = 0;
    std::string reason, reference, createdAt;
};

struct SaleItem {
    long long id = 0, saleId = 0, productId = 0;
    std::string sku, name;
    long long quantity = 0, unitCents = 0, subtotalCents = 0;
};

struct Sale {
    long long id = 0;
    std::string transactionNo, receiptNo;
    long long userId = 0;
    std::string staffName;
    std::string paymentMethod;
    long long totalCents = 0, receivedCents = 0, changeCents = 0;
    std::string status, notes, voidReason, voidedByName, voidedAt, createdAt;
    long long itemCount = 0;  // units on the sale, filled for list views
    std::vector<SaleItem> items;
};

Json toJson(const User& u);
Json toJson(const Category& c);
Json toJson(const Supplier& s);
Json toJson(const Product& p, bool includeCost);
Json toJson(const StockMovement& m);
Json toJson(const SaleItem& i);
Json toJson(const Sale& s, bool withItems);
