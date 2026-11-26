#pragma once

#include <ctime>
#include <map>
#include <optional>
#include <set>
#include <string>

#include "../repositories/UserRepository.h"

// The logged-in user as the rest of the app sees them.
struct AuthUser {
    long long id = 0;
    std::string username, fullName, roleCode, roleName;
    long long roleId = 0;
    std::set<std::string> permissions;

    bool can(const std::string& permission) const { return permissions.count(permission) > 0; }
    bool isSuperAdmin() const { return roleCode == "super_admin"; }
};

class AuthService {
public:
    explicit AuthService(UserRepository& users) : users_(users) {}

    // Throws AppError(401) for a bad login, AppError(429-ish -> 403) when locked.
    AuthUser login(const std::string& username, const std::string& password);

    // Used on every request: reloads role and permissions so changes apply immediately.
    std::optional<AuthUser> load(long long userId);

private:
    struct Attempts {
        int failures = 0;
        std::time_t lockedUntil = 0;
    };

    UserRepository& users_;
    std::map<std::string, Attempts> attempts_;
};
