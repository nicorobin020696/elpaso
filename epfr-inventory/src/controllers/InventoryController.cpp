#include "ApiContext.h"

#include <filesystem>

#include "../core/Errors.h"
#include "../core/Util.h"

namespace {

const size_t kMaxImageBytes = 2 * 1024 * 1024;

// Looks at the first bytes of the file, the file name from the browser is not trusted.
std::string imageExtension(const std::string& data) {
    if (data.size() > 8 && data.compare(0, 8, "\x89PNG\r\n\x1a\n") == 0) return ".png";
    if (data.size() > 3 && static_cast<unsigned char>(data[0]) == 0xFF && static_cast<unsigned char>(data[1]) == 0xD8 &&
        static_cast<unsigned char>(data[2]) == 0xFF)
        return ".jpg";
    if (data.size() > 6 && data.compare(0, 4, "GIF8") == 0) return ".gif";
    if (data.size() > 12 && data.compare(0, 4, "RIFF") == 0 && data.compare(8, 4, "WEBP") == 0) return ".webp";
    return "";
}

ProductFilter filterFromQuery(const HttpRequest& req, const AuthUser& user) {
    ProductFilter f;
    f.search = util::trim(req.queryValue("search"));
    f.categoryId = util::parseInt(req.queryValue("category_id"), 0);
    f.supplierId = util::parseInt(req.queryValue("supplier_id"), 0);
    f.stock = req.queryValue("stock");
    f.sortBy = req.queryValue("sort", "name");
    f.descending = req.queryValue("dir") == "desc";

    // archived products are only for people who manage the inventory
    std::string status = req.queryValue("status", "active");
    f.status = user.can("inventory.manage") && (status == "archived" || status == "all") ? status : "active";
    return f;
}

}  // namespace

void registerInventoryRoutes(Router& router, ApiContext& ctx) {
    addApi(router, ctx, "GET", "/api/products", "inventory.view",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               bool cost = user.can("inventory.manage");
               Json arr = Json::array();
               for (const auto& p : c.inventory.list(filterFromQuery(req, user))) arr.push(toJson(p, cost));
               Json j = Json::object();
               j["count"] = static_cast<long long>(arr.size());
               j["products"] = arr;
               res.json(j);
           });

    addApi(router, ctx, "GET", "/api/products/:id", "inventory.view",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               long long id = idParam(req);
               bool manage = user.can("inventory.manage");
               Product p = c.inventory.get(id);
               if (p.status == "archived" && !manage) throw notFound("Product not found.");

               Json j = toJson(p, manage);
               if (manage || user.can("stock.adjust")) {
                   Json moves = Json::array();
                   for (const auto& m : c.inventory.movements(id)) moves.push(toJson(m));
                   j["movements"] = moves;
               }
               res.json(j);
           });

    addApi(router, ctx, "POST", "/api/products", "inventory.manage",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               res.json(toJson(c.inventory.create(user, requestBody(req)), true), 201);
           });

    addApi(router, ctx, "PUT", "/api/products/:id", "inventory.manage",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               res.json(toJson(c.inventory.update(user, idParam(req), requestBody(req)), true));
           });

    addApi(router, ctx, "DELETE", "/api/products/:id", "inventory.manage",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               bool deleted = c.inventory.remove(user, idParam(req));
               Json j = Json::object();
               j["deleted"] = deleted;
               j["archived"] = !deleted;
               j["message"] = deleted ? "Product deleted." : "This product has sales history, so it was archived instead of deleted.";
               res.json(j);
           });

    addApi(router, ctx, "POST", "/api/products/:id/archive", "inventory.manage",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               c.inventory.archive(user, idParam(req));
               res.json(toJson(c.inventory.get(idParam(req)), true));
           });

    addApi(router, ctx, "POST", "/api/products/:id/restore", "inventory.manage",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               c.inventory.restore(user, idParam(req));
               res.json(toJson(c.inventory.get(idParam(req)), true));
           });

    addApi(router, ctx, "POST", "/api/products/:id/adjust", "stock.adjust",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               res.json(toJson(c.inventory.adjustStock(user, idParam(req), requestBody(req)), user.can("inventory.manage")));
           });

    addApi(router, ctx, "GET", "/api/movements", "inventory.manage",
           [](ApiContext& c, const AuthUser&, HttpRequest&, HttpResponse& res) {
               Json arr = Json::array();
               for (const auto& m : c.inventory.recentMovements()) arr.push(toJson(m));
               Json j = Json::object();
               j["movements"] = arr;
               res.json(j);
           });

    // Images come in as base64 inside JSON: { "data": "..." }
    addApi(router, ctx, "POST", "/api/uploads", "inventory.manage",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               Json body = requestBody(req);
               std::string data = util::base64Decode(body.at("data").str());
               if (data.empty()) throw badRequest("No image was received.");
               if (data.size() > kMaxImageBytes) throw badRequest("The image is larger than 2 MB.");
               std::string ext = imageExtension(data);
               if (ext.empty()) throw badRequest("Only PNG, JPG, GIF or WEBP images are accepted.");

               std::string name = util::randomHex(12) + ext;
               if (!util::writeFile(c.config.resolvePath("data/uploads/" + name), data))
                   throw AppError(500, "The image could not be saved.");

               Json j = Json::object();
               j["path"] = "uploads/" + name;
               res.json(j, 201);
           });
}
