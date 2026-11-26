#include "ApiContext.h"

void registerSettingsRoutes(Router& router, ApiContext& ctx) {
    addApi(router, ctx, "GET", "/api/settings/company", kLoggedIn,
           [](ApiContext& c, const AuthUser&, HttpRequest&, HttpResponse& res) { res.json(c.settingsService.company()); });

    addApi(router, ctx, "PUT", "/api/settings/company", "settings.manage",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               res.json(c.settingsService.updateCompany(requestBody(req)));
           });

    addApi(router, ctx, "GET", "/api/settings/database", "db.manage",
           [](ApiContext& c, const AuthUser&, HttpRequest&, HttpResponse& res) { res.json(c.settingsService.databaseInfo()); });

    addApi(router, ctx, "POST", "/api/settings/database/test", "db.manage",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               res.json(c.settingsService.testConnection(requestBody(req)));
           });

    addApi(router, ctx, "PUT", "/api/settings/database", "db.manage",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               res.json(c.settingsService.saveConnection(requestBody(req)));
           });
}
