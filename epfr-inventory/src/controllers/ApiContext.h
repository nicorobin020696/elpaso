#pragma once

#include <functional>
#include <mutex>
#include <string>

#include "../config/AppConfig.h"
#include "../db/Database.h"
#include "../http/HttpTypes.h"
#include "../http/Router.h"
#include "../http/SessionStore.h"
#include "../repositories/CatalogRepository.h"
#include "../repositories/ProductRepository.h"
#include "../repositories/ReportRepository.h"
#include "../repositories/SaleRepository.h"
#include "../repositories/SettingsRepository.h"
#include "../repositories/UserRepository.h"
#include "../services/AuthService.h"
#include "../services/CatalogService.h"
#include "../services/ExportService.h"
#include "../services/InventoryService.h"
#include "../services/ReportService.h"
#include "../services/SalesService.h"
#include "../services/SettingsService.h"
#include "../services/UserService.h"

// Everything a controller needs, created once at startup.
class ApiContext {
public:
    ApiContext(AppConfig& config, Database& db);

    AppConfig& config;
    Database& db;

    UserRepository users;
    CatalogRepository catalog;
    ProductRepository products;
    SaleRepository sales;
    SettingsRepository settings;
    ReportRepository reportData;

    AuthService auth;
    UserService userService;
    InventoryService inventory;
    CatalogService catalogService;
    SalesService salesService;
    ReportService reports;
    ExportService exports;
    SettingsService settingsService;

    SessionStore sessions;
    std::mutex dbMutex;  // one connection, so one request at a time touches the database
};

using ApiHandler = std::function<void(ApiContext&, const AuthUser&, HttpRequest&, HttpResponse&)>;

constexpr const char* kPublic = "-";     // no login needed
constexpr const char* kLoggedIn = "";    // any logged-in user

// Registers a route that is wrapped with: login check, permission check, database lock
// and translation of exceptions into JSON error responses.
void addApi(Router& router, ApiContext& ctx, const std::string& method, const std::string& pattern,
            const std::string& permission, ApiHandler handler);

// Request helpers
Json requestBody(const HttpRequest& req);
long long idParam(const HttpRequest& req, const char* name = "id");
std::string sessionToken(const HttpRequest& req);
Json userSummary(ApiContext& ctx, const AuthUser& user);  // user + permissions + app info + company

void registerAuthRoutes(Router& router, ApiContext& ctx);
void registerCatalogRoutes(Router& router, ApiContext& ctx);
void registerInventoryRoutes(Router& router, ApiContext& ctx);
void registerSalesRoutes(Router& router, ApiContext& ctx);
void registerReportRoutes(Router& router, ApiContext& ctx);
void registerUserRoutes(Router& router, ApiContext& ctx);
void registerSettingsRoutes(Router& router, ApiContext& ctx);
