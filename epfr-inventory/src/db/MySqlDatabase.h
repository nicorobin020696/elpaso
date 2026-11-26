#pragma once

#include <memory>
#include <string>

#include "../config/AppConfig.h"
#include "Database.h"

#ifdef EPFR_WITH_MYSQL

namespace sql { class Connection; }

// MySQL / MariaDB driver built on MySQL Connector/C++ (the JDBC style API).
class MySqlDatabase : public Database {
public:
    explicit MySqlDatabase(const DatabaseConfig& cfg);
    ~MySqlDatabase() override;

    std::string driverName() const override { return "mysql"; }
    std::string description() const override;

    std::vector<Row> query(const std::string& sql, const Params& params = {}) override;
    long long execute(const std::string& sql, const Params& params = {}) override;
    long long lastInsertId() override;

    void begin() override;
    void commit() override;
    void rollback() override;

private:
    DatabaseConfig cfg_;
    std::unique_ptr<sql::Connection> conn_;
};

#endif  // EPFR_WITH_MYSQL
