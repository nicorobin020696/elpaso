#include "MySqlDatabase.h"

#ifdef EPFR_WITH_MYSQL

#include <mysql_driver.h>
#include <mysql_connection.h>
#include <cppconn/exception.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/resultset_metadata.h>
#include <cppconn/statement.h>

namespace {

void bindAll(sql::PreparedStatement& ps, const Params& params) {
    for (size_t i = 0; i < params.size(); ++i) {
        unsigned idx = static_cast<unsigned>(i) + 1;
        const DbValue& v = params[i];
        switch (v.kind()) {
            case DbValue::Kind::Null: ps.setNull(idx, sql::DataType::VARCHAR); break;
            case DbValue::Kind::Int: ps.setInt64(idx, v.asInt()); break;
            case DbValue::Kind::Real: ps.setDouble(idx, v.asReal()); break;
            case DbValue::Kind::Text: ps.setString(idx, v.asText()); break;
        }
    }
}

}  // namespace

MySqlDatabase::MySqlDatabase(const DatabaseConfig& cfg) : cfg_(cfg) {
    try {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_driver_instance();
        sql::ConnectOptionsMap opts;
        opts["hostName"] = sql::SQLString(cfg.host);
        opts["userName"] = sql::SQLString(cfg.user);
        opts["password"] = sql::SQLString(cfg.password);
        opts["schema"] = sql::SQLString(cfg.name);
        opts["port"] = cfg.port;
        opts["OPT_RECONNECT"] = true;
        conn_.reset(driver->connect(opts));

        std::unique_ptr<sql::Statement> st(conn_->createStatement());
        st->execute("SET NAMES utf8mb4");
    } catch (sql::SQLException& e) {
        throw DbError(std::string("Cannot connect to MySQL at ") + cfg.host + ":" + std::to_string(cfg.port) + " - " +
                      e.what());
    }
}

MySqlDatabase::~MySqlDatabase() = default;

std::string MySqlDatabase::description() const {
    return "MySQL/MariaDB " + cfg_.host + ":" + std::to_string(cfg_.port) + " / " + cfg_.name;
}

std::vector<Row> MySqlDatabase::query(const std::string& sql, const Params& params) {
    try {
        std::unique_ptr<sql::PreparedStatement> ps(conn_->prepareStatement(sql));
        bindAll(*ps, params);
        std::unique_ptr<sql::ResultSet> rs(ps->executeQuery());
        sql::ResultSetMetaData* md = rs->getMetaData();
        unsigned cols = md->getColumnCount();

        std::vector<Row> rows;
        while (rs->next()) {
            Row row;
            for (unsigned c = 1; c <= cols; ++c) {
                bool isNull = rs->isNull(c);
                row.set(md->getColumnLabel(c).asStdString(), isNull ? "" : rs->getString(c).asStdString(), isNull);
            }
            rows.push_back(std::move(row));
        }
        return rows;
    } catch (sql::SQLException& e) {
        throw DbError(std::string("SQL error: ") + e.what());
    }
}

long long MySqlDatabase::execute(const std::string& sql, const Params& params) {
    try {
        std::unique_ptr<sql::PreparedStatement> ps(conn_->prepareStatement(sql));
        bindAll(*ps, params);
        return ps->executeUpdate();
    } catch (sql::SQLException& e) {
        throw DbError(std::string("SQL error: ") + e.what());
    }
}

long long MySqlDatabase::lastInsertId() {
    auto rows = query("SELECT LAST_INSERT_ID() AS v");
    return rows.empty() ? 0 : rows.front().i64("v");
}

void MySqlDatabase::begin() {
    try { conn_->setAutoCommit(false); }
    catch (sql::SQLException& e) { throw DbError(e.what()); }
}

void MySqlDatabase::commit() {
    try {
        conn_->commit();
        conn_->setAutoCommit(true);
    } catch (sql::SQLException& e) { throw DbError(e.what()); }
}

void MySqlDatabase::rollback() {
    try {
        conn_->rollback();
        conn_->setAutoCommit(true);
    } catch (sql::SQLException& e) { throw DbError(e.what()); }
}

#endif  // EPFR_WITH_MYSQL
