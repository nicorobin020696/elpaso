#include "ApiContext.h"

#include "../core/Errors.h"
#include "../core/Util.h"

void registerCatalogRoutes(Router& router, ApiContext& ctx) {
    // ---- categories ----
    addApi(router, ctx, "GET", "/api/categories", "categories.view",
           [](ApiContext& c, const AuthUser&, HttpRequest&, HttpResponse& res) {
               Json arr = Json::array();
               for (const auto& cat : c.catalogService.categories()) arr.push(toJson(cat));
               Json j = Json::object();
               j["categories"] = arr;
               res.json(j);
           });

    addApi(router, ctx, "POST", "/api/categories", "categories.manage",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               res.json(toJson(c.catalogService.createCategory(requestBody(req))), 201);
           });

    addApi(router, ctx, "PUT", "/api/categories/:id", "categories.manage",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               res.json(toJson(c.catalogService.updateCategory(idParam(req), requestBody(req))));
           });

    addApi(router, ctx, "DELETE", "/api/categories/:id", "categories.manage",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               c.catalogService.deleteCategory(idParam(req));
               Json j = Json::object();
               j["ok"] = true;
               res.json(j);
           });

    // ---- suppliers ----
    addApi(router, ctx, "GET", "/api/suppliers", "suppliers.view",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               Json arr = Json::array();
               for (const auto& s : c.catalogService.suppliers(req.queryValue("search"), req.queryValue("status")))
                   arr.push(toJson(s));
               Json j = Json::object();
               j["suppliers"] = arr;
               res.json(j);
           });

    addApi(router, ctx, "GET", "/api/suppliers/:id", "suppliers.view",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               long long id = idParam(req);
               Json j = toJson(c.catalogService.supplier(id));

               ProductFilter f;
               f.supplierId = id;
               f.status = "active";
               Json items = Json::array();
               for (const auto& p : c.inventory.list(f)) items.push(toJson(p, user.can("inventory.manage")));
               j["products"] = items;
               res.json(j);
           });

    addApi(router, ctx, "POST", "/api/suppliers", "suppliers.manage",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               res.json(toJson(c.catalogService.createSupplier(requestBody(req))), 201);
           });

    addApi(router, ctx, "PUT", "/api/suppliers/:id", "suppliers.manage",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               res.json(toJson(c.catalogService.updateSupplier(idParam(req), requestBody(req))));
           });

    addApi(router, ctx, "DELETE", "/api/suppliers/:id", "suppliers.manage",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               c.catalogService.deleteSupplier(idParam(req));
               Json j = Json::object();
               j["ok"] = true;
               res.json(j);
           });
}
