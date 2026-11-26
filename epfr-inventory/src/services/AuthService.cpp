#include "AuthService.h"

#include "../core/Crypto.h"
#include "../core/Errors.h"
#include "../core/Util.h"

namespace {

const int kMaxFailures = 5;
const int kLockSeconds = 60;

AuthUser makeAuthUser(const User& u, const std::vector<std::string>& perms) {
    AuthUser a;
    a.id = u.id;
    a.username = u.username;
    a.fullName = u.fullName;
    a.roleCode = u.roleCode;
    a.roleName = u.roleName;
    a.roleId = u.roleId;
    a.permissions.insert(perms.begin(), perms.end());
    return a;
}

}  // namespace

AuthUser AuthService::login(const std::string& usernameIn, const std::string& password) {
    std::string username = util::toLower(util::trim(usernameIn));
    if (username.empty() || password.empty()) throw badRequest("Enter your username and password.");

    Attempts& att = attempts_[username];
    std::time_t now = std::time(nullptr);
    if (att.lockedUntil > now)
        throw forbidden("Too many failed attempts. Please wait a minute and try again.");

    auto user = users_.findByUsername(username);
    // Verify against a dummy hash when the user does not exist so timing stays similar.
    static const std::string dummy = crypto::hashPassword("not-a-real-password");
    bool ok = crypto::verifyPassword(password, user ? user->passwordHash : dummy) && user.has_value();

    if (!ok || user->status != "active") {
        if (++att.failures >= kMaxFailures) {
            att.lockedUntil = now + kLockSeconds;
            att.failures = 0;
        }
        if (ok && user->status != "active") throw forbidden("This account has been disabled. Please contact an administrator.");
        throw unauthorized("Incorrect username or password.");
    }

    att = Attempts{};
    users_.touchLogin(user->id, util::nowTimestamp());
    return makeAuthUser(*user, users_.permissionsForRole(user->roleId));
}

std::optional<AuthUser> AuthService::load(long long userId) {
    auto user = users_.findById(userId);
    if (!user || user->status != "active") return std::nullopt;
    return makeAuthUser(*user, users_.permissionsForRole(user->roleId));
}
