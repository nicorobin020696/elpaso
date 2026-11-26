#include "ApiContext.h"

#include "../core/Errors.h"
#include "../core/Util.h"

namespace {

void sendCsv(HttpResponse& res, const CsvFile& file) {
    res.status = 200;
    res.contentType = "text/csv; charset=utf-8";
    res.body = file.content;
    res.addHeader("Content-Disposition", "attachment; filename=\"" + util::sanitizeFileName(file.filename) + "\"");
    res.addHeader("Cache-Control", "no-store");
}

}  // namespace

void registerReportRoutes(Router& router, ApiContext& ctx) {
    addApi(router, ctx, "GET", "/api/dashboard", "dashboard.view",
           [](ApiContext& c, const AuthUser& user, HttpRequest& req, HttpResponse& res) {
               res.json(c.reports.dashboard(user, req.queryValue("from"), req.queryValue("to")));
           });

    addApi(router, ctx, "GET", "/api/reports/sales", "reports.view",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               res.json(c.reports.salesReport(req.queryValue("from"), req.queryValue("to"), req.queryValue("group", "day")));
           });

    addApi(router, ctx, "GET", "/api/reports/inventory", "reports.view",
           [](ApiContext& c, const AuthUser&, HttpRequest&, HttpResponse& res) { res.json(c.reports.inventoryReport()); });

    // ---- CSV exports ----
    addApi(router, ctx, "GET", "/api/export/inventory", "reports.export",
           [](ApiContext& c, const AuthUser&, HttpRequest&, HttpResponse& res) { sendCsv(res, c.exports.inventory()); });

    addApi(router, ctx, "GET", "/api/export/inventory-report", "reports.export",
           [](ApiContext& c, const AuthUser&, HttpRequest&, HttpResponse& res) { sendCsv(res, c.exports.inventoryReport()); });

    addApi(router, ctx, "GET", "/api/export/sales-records", "reports.export",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               sendCsv(res, c.exports.salesRecords(req.queryValue("from"), req.queryValue("to")));
           });

    addApi(router, ctx, "GET", "/api/export/transactions", "reports.export",
           [](ApiContext& c, const AuthUser&, HttpRequest& req, HttpResponse& res) {
               sendCsv(res, c.exports.transactions(req.queryValue("from"), req.queryValue("to")));
           });
}
