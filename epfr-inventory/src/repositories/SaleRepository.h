#pragma once

#include <optional>
#include <string>
#include <vector>

#include "../db/Database.h"
#include "../models/Models.h"

struct SaleFilter {
    std::string from, to;  // inclusive dates, may be empty
    std::string search;
    std::string status;    // completed / voided / empty = both
    long long userId = 0;  // 0 = every user
    long long limit = 500;
};

class SaleRepository {
public:
    explicit SaleRepository(Database& db) : db_(db) {}

    long long countForPrefix(const std::string& transactionPrefix);
    long long insertSale(const Sale& s, const std::string& createdAt);
    void insertItem(long long saleId, const SaleItem& item);
    void insertReceipt(long long saleId, const std::string& receiptNo, const std::string& createdAt);
    void markVoided(long long saleId, long long byUserId, const std::string& reason, const std::string& when);

    std::vector<Sale> list(const SaleFilter& f);
    std::optional<Sale> findById(long long id);  // with items
    std::optional<Sale> findByTransactionNo(const std::string& txn);

private:
    static Sale fromRow(const Row& r);
    Database& db_;
};
