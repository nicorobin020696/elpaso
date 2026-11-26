#pragma once

#include <optional>
#include <string>
#include <vector>

#include "../db/Database.h"
#include "../models/Models.h"

struct RoleInfo {
    long long id = 0;
    std::string code, name, description;
    std::vector<std::string> permissions;
};

struct PermissionInfo {
    long long id = 0;
    std::string code, module, description;
};

class UserRepository {
public:
    explicit UserRepository(Database& db) : db_(db) {}

    std::vector<User> list();
    std::optional<User> findById(long long id);
    std::optional<User> findByUsername(const std::string& username);

    long long insert(const User& u, const std::string& createdAt);
    void update(const User& u);
    void setPassword(long long id, const std::string& hash);
    void touchLogin(long long id, const std::string& when);
    void remove(long long id);
    bool hasActivity(long long id);
    long long countActiveInRole(long long roleId);

    std::vector<RoleInfo> roles();
    std::optional<RoleInfo> roleById(long long id);
    std::optional<RoleInfo> roleByCode(const std::string& code);
    std::vector<std::string> permissionsForRole(long long roleId);
    std::vector<PermissionInfo> allPermissions();
    void setRolePermissions(long long roleId, const std::vector<std::string>& codes);

private:
    static User fromRow(const Row& r);
    Database& db_;
};
