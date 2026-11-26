#include "ApiContext.h"

#include "../core/Errors.h"

void registerAuthRoutes(Router& router, ApiContext& ctx) {
    // what the login screen needs before anyone has signed in
    addApi(router, ctx, "GET", "/api/app-info", kPublic,
           [](ApiContext& c, const AuthUser&, HttpRequest&, HttpResponse& res) {
               Json j = c.settingsService.appInfo();
               if (j.at("demo_data").boolean()) {
                   Json accounts = Json::array();
                   const char* rows[][3] = {{"Super Admin", "superadmin", "Super@123"},
                                            {"Admin", "admin", "Admin@123"},
                                            {"Staff", "staff1", "Staff@123"}};
                   for (auto& r : rows) {
                       Json a = Json::object();
                       a["role"] = r[0];
                       a["username"] = r[1];
                       a["password"] = r[2];
                       accounts.push(a);
                   }
                   j["demo_accounts"] = accounts;
               }
               res.json(j);
           });

    addApi(router, ctx, "POST", "/api/login", kPublic,
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               Json body = requestBody(req);
               AuthUser user = c.auth.login(body.at("username").str(), body.at("password").str());
               std::string token = c.sessions.create(user.id);
               res.addHeader("Set-Cookie", "epfr_sid=" + token + "; Path=/; HttpOnly; SameSite=Strict");
               res.json(userSummary(c, user));
           });

    addApi(router, ctx, "POST", "/api/logout", kPublic,
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               c.sessions.destroy(sessionToken(req));
               res.addHeader("Set-Cookie", "epfr_sid=; Path=/; HttpOnly; SameSite=Strict; Max-Age=0");
               Json j = Json::object();
               j["ok"] = true;
               res.json(j);
           });

    addApi(router, ctx, "GET", "/api/me", kLoggedIn,
           [](ApiContext& c, const AuthUser& user, HttpRequest&, HttpResponse& res) { res.json(userSummary(c, user)); });

    addApi(router, ctx, "POST", "/api/me/password", kLoggedIn,
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               Json body = requestBody(req);
               c.userService.changeOwnPassword(user, body.at("current_password").str(), body.at("new_password").str());
               Json j = Json::object();
               j["ok"] = true;
               res.json(j);
           });
}
