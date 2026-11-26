#include "ApiContext.h"

#include "../core/Errors.h"
#include "../core/Util.h"

namespace {

SaleFilter filterFromQuery(const HttpRequest& req) {
    SaleFilter f;
    f.from = req.queryValue("from");
    f.to = req.queryValue("to");
    f.search = util::trim(req.queryValue("search"));
    f.status = req.queryValue("status");
    if ((!f.from.empty() && !util::isValidDate(f.from)) || (!f.to.empty() && !util::isValidDate(f.to)))
        throw badRequest("Please enter valid dates.");
    f.limit = 1000;
    return f;
}

Json saleList(const std::vector<Sale>& sales) {
    Json arr = Json::array();
    for (const auto& s : sales) arr.push(toJson(s, false));
    Json j = Json::object();
    j["count"] = static_cast<long long>(arr.size());
    j["sales"] = arr;
    return j;
}

}  // namespace

void registerSalesRoutes(Router& router, ApiContext& ctx) {
    addApi(router, ctx, "POST", "/api/sales", "sales.create",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               CheckoutRequest cr = SalesService::parseRequest(requestBody(req));
               Sale sale = c.salesService.checkout(user, cr);
               Json j = Json::object();
               j["sale"] = toJson(sale, true);
               j["company"] = c.salesService.companyInfo();
               res.json(j, 201);
           });

    addApi(router, ctx, "GET", "/api/sales", kLoggedIn,
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               if (!user.can("sales.view_all") && !user.can("sales.view_own"))
                   throw forbidden("You do not have permission to view transactions.");
               res.json(saleList(c.salesService.list(user, filterFromQuery(req))));
           });

    addApi(router, ctx, "GET", "/api/sales/:id", kLoggedIn,
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               if (!user.can("sales.view_all") && !user.can("sales.view_own"))
                   throw forbidden("You do not have permission to view transactions.");
               Json j = Json::object();
               j["sale"] = toJson(c.salesService.get(user, idParam(req)), true);
               j["company"] = c.salesService.companyInfo();
               res.json(j);
           });

    addApi(router, ctx, "POST", "/api/sales/:id/void", "sales.void",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               Sale s = c.salesService.voidSale(user, idParam(req), requestBody(req).at("reason").str());
               res.json(toJson(s, true));
           });

    // Receipts are the same records, shown with the company details for printing.
    addApi(router, ctx, "GET", "/api/receipts", "receipts.print",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               res.json(saleList(c.salesService.list(user, filterFromQuery(req))));
           });

    addApi(router, ctx, "GET", "/api/receipts/:id", "receipts.print",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               Json j = Json::object();
               j["sale"] = toJson(c.salesService.get(user, idParam(req)), true);
               j["company"] = c.salesService.companyInfo();
               res.json(j);
           });
}
