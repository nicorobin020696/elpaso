#pragma once

#include <string>
#include <utility>
#include <vector>

#include "../core/Json.h"
#include "../repositories/ProductRepository.h"
#include "../repositories/SaleRepository.h"
#include "../repositories/SettingsRepository.h"
#include "AuthService.h"

struct CheckoutRequest {
    std::vector<std::pair<long long, long long>> lines;  // product id, quantity
    std::string paymentMethod = "Cash";
    long long receivedCents = 0;
    std::string notes;
};

class SalesService {
public:
    SalesService(Database& db, ProductRepository& products, SaleRepository& sales, SettingsRepository& settings)
        : db_(db), products_(products), sales_(sales), settings_(settings) {}

    static CheckoutRequest parseRequest(const Json& body);

    // Validates, saves the sale, deducts stock and creates the receipt in one
    // database transaction. Prices always come from the database, never from the client.
    Sale checkout(const AuthUser& actor, const CheckoutRequest& req);

    std::vector<Sale> list(const AuthUser& actor, SaleFilter filter);
    Sale get(const AuthUser& actor, long long id);
    Sale voidSale(const AuthUser& actor, long long id, const std::string& reason);

    Json companyInfo();

private:
    Database& db_;
    ProductRepository& products_;
    SaleRepository& sales_;
    SettingsRepository& settings_;
};
