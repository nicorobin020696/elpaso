#include "UserService.h"

#include <set>

#include "../core/Crypto.h"
#include "../core/Errors.h"
#include "../core/Util.h"
#include "Validation.h"

std::vector<User> UserService::list() { return users_.list(); }

void UserService::checkPassword(const std::string& pw) {
    if (pw.size() < 8) throw badRequest("Password must be at least 8 characters long.");
    if (pw.size() > 128) throw badRequest("Password is too long.");
}

// Admins may only look after Staff accounts. Super Admins can manage everyone.
void UserService::checkCanManage(const AuthUser& actor, const User& target) {
    if (!actor.can("users.manage")) throw forbidden("You do not have permission to manage users.");
    if (!actor.isSuperAdmin() && target.roleCode != "staff")
        throw forbidden("Only a Super Admin can manage Admin and Super Admin accounts.");
}

User UserService::create(const AuthUser& actor, const Json& body) {
    if (!actor.can("users.manage")) throw forbidden("You do not have permission to manage users.");

    User u;
    u.username = util::toLower(validate::text(body, "username", "Username", 40));
    if (u.username.size() < 3 || !validate::simpleToken(u.username))
        throw badRequest("Username must be at least 3 characters (letters, numbers, dot, dash, underscore).");
    u.fullName = validate::text(body, "full_name", "Full name", 100);
    u.email = validate::text(body, "email", "Email", 120, false);
    u.status = body.at("status").str("active") == "disabled" ? "disabled" : "active";
    std::string password = body.at("password").str();
    checkPassword(password);

    auto role = users_.roleByCode(body.at("role").str("staff"));
    if (!role) throw badRequest("Unknown role.");
    if (!actor.isSuperAdmin() && role->code != "staff")
        throw forbidden("Only a Super Admin can create Admin or Super Admin accounts.");
    u.roleId = role->id;

    if (users_.findByUsername(u.username)) throw conflict("That username is already taken.");

    u.passwordHash = crypto::hashPassword(password);
    u.id = users_.insert(u, util::nowTimestamp());
    return *users_.findById(u.id);
}

User UserService::update(const AuthUser& actor, long long id, const Json& body) {
    auto target = users_.findById(id);
    if (!target) throw notFound("User not found.");
    checkCanManage(actor, *target);

    User u = *target;
    u.fullName = validate::text(body, "full_name", "Full name", 100);
    u.email = validate::text(body, "email", "Email", 120, false);

    std::string roleCode = body.at("role").str(target->roleCode);
    std::string status = body.at("status").str(target->status);
    if (status != "active" && status != "disabled") throw badRequest("Invalid status.");

    auto role = users_.roleByCode(roleCode);
    if (!role) throw badRequest("Unknown role.");
    if (!actor.isSuperAdmin() && role->code != "staff")
        throw forbidden("Only a Super Admin can assign the Admin or Super Admin role.");

    if (id == actor.id && (role->id != target->roleId || status != "active"))
        throw badRequest("You cannot change your own role or disable your own account.");

    // never leave the system without an active Super Admin
    bool wasActiveSuper = target->roleCode == "super_admin" && target->status == "active";
    bool stillActiveSuper = role->code == "super_admin" && status == "active";
    if (wasActiveSuper && !stillActiveSuper && users_.countActiveInRole(target->roleId) <= 1)
        throw badRequest("There must be at least one active Super Admin.");

    u.roleId = role->id;
    u.status = status;
    users_.update(u);
    return *users_.findById(id);
}

void UserService::resetPassword(const AuthUser& actor, long long id, const std::string& newPassword) {
    auto target = users_.findById(id);
    if (!target) throw notFound("User not found.");
    checkCanManage(actor, *target);
    checkPassword(newPassword);
    users_.setPassword(id, crypto::hashPassword(newPassword));
}

void UserService::changeOwnPassword(const AuthUser& actor, const std::string& current, const std::string& next) {
    auto me = users_.findById(actor.id);
    if (!me) throw notFound("User not found.");
    if (!crypto::verifyPassword(current, me->passwordHash)) throw badRequest("Your current password is incorrect.");
    checkPassword(next);
    users_.setPassword(actor.id, crypto::hashPassword(next));
}

bool UserService::remove(const AuthUser& actor, long long id) {
    auto target = users_.findById(id);
    if (!target) throw notFound("User not found.");
    checkCanManage(actor, *target);
    if (id == actor.id) throw badRequest("You cannot delete your own account.");
    if (target->roleCode == "super_admin" && target->status == "active" && users_.countActiveInRole(target->roleId) <= 1)
        throw badRequest("There must be at least one active Super Admin.");

    if (users_.hasActivity(id)) {
        User u = *target;
        u.status = "disabled";
        users_.update(u);
        return false;
    }
    users_.remove(id);
    return true;
}

Json UserService::rolesAndPermissions() {
    Json out = Json::object();
    Json roles = Json::array();
    for (const auto& r : users_.roles()) {
        Json j = Json::object();
        j["id"] = r.id;
        j["code"] = r.code;
        j["name"] = r.name;
        j["description"] = r.description;
        Json perms = Json::array();
        for (const auto& p : r.permissions) perms.push(p);
        j["permissions"] = perms;
        j["locked"] = r.code == "super_admin";
        roles.push(j);
    }
    out["roles"] = roles;

    Json perms = Json::array();
    for (const auto& p : users_.allPermissions()) {
        Json j = Json::object();
        j["code"] = p.code;
        j["module"] = p.module;
        j["description"] = p.description;
        perms.push(j);
    }
    out["permissions"] = perms;
    return out;
}

void UserService::setRolePermissions(const AuthUser& actor, long long roleId, const std::vector<std::string>& codes) {
    if (!actor.can("roles.manage")) throw forbidden("You do not have permission to change role permissions.");
    auto role = users_.roleById(roleId);
    if (!role) throw notFound("Role not found.");
    if (role->code == "super_admin") throw badRequest("The Super Admin role always has every permission.");

    std::set<std::string> valid;
    for (const auto& p : users_.allPermissions()) valid.insert(p.code);
    std::vector<std::string> clean;
    for (const auto& c : codes) {
        if (!valid.count(c)) throw badRequest("Unknown permission: " + c);
        // these stay with the Super Admin so an Admin cannot hand them out
        if (c == "roles.manage" || c == "settings.manage" || c == "db.manage")
            throw badRequest("The permission '" + c + "' is reserved for the Super Admin role.");
        clean.push_back(c);
    }
    users_.setRolePermissions(roleId, clean);
}
