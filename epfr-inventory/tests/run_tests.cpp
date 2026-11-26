// Plain test runner, no framework. Run from the project folder:  ./build/epfr_tests
#include <cstdlib>
#include <iostream>
#include <memory>

#include "config/AppConfig.h"
#include "core/Crypto.h"
#include "core/Errors.h"
#include "core/Json.h"
#include "core/Util.h"
#include "db/DatabaseFactory.h"
#include "db/SqliteDatabase.h"
#include "repositories/CatalogRepository.h"
#include "repositories/ProductRepository.h"
#include "repositories/ReportRepository.h"
#include "repositories/SaleRepository.h"
#include "repositories/SettingsRepository.h"
#include "repositories/UserRepository.h"
#include "services/AuthService.h"
#include "services/CatalogService.h"
#include "services/DemoSeeder.h"
#include "services/ExportService.h"
#include "services/InventoryService.h"
#include "services/ReportService.h"
#include "services/SalesService.h"
#include "services/UserService.h"

static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond)                                                               \
    do {                                                                          \
        ++g_checks;                                                               \
        if (!(cond)) {                                                            \
            ++g_failed;                                                           \
            std::cout << "  FAIL  " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; \
        }                                                                         \
    } while (0)

#define CHECK_THROWS(expr, expectedStatus)                                        \
    do {                                                                          \
        ++g_checks;                                                               \
        bool threw = false;                                                       \
        try { expr; } catch (const AppError& e) { threw = e.status() == (expectedStatus); } \
        catch (...) {}                                                            \
        if (!threw) {                                                             \
            ++g_failed;                                                           \
            std::cout << "  FAIL  " << __FILE__ << ":" << __LINE__ << "  expected AppError " #expectedStatus " from " #expr "\n"; \
        }                                                                         \
    } while (0)

static void testCrypto() {
    std::cout << "crypto\n";
    CHECK(crypto::toHex(crypto::sha256("abc")) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(crypto::toHex(crypto::pbkdf2Sha256("password", "salt", 1, 32)) ==
          "120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b");
    CHECK(crypto::toHex(crypto::pbkdf2Sha256("password", "salt", 2, 32)) ==
          "ae4d0c95af6b46d32d0adff928f06dd02a303f8ef3c251dfd6e2d85a95474c43");
    std::string h = crypto::hashPassword("Secret#123");
    CHECK(crypto::verifyPassword("Secret#123", h));
    CHECK(!crypto::verifyPassword("secret#123", h));
    CHECK(h != crypto::hashPassword("Secret#123"));  // random salt
}

static void testJsonAndDates() {
    std::cout << "json / dates / csv\n";
    Json j = Json::parse(R"({"a":1,"b":[true,null,"x\né"],"c":{"d":2.5}})");
    CHECK(j.at("a").integer() == 1);
    CHECK(j.at("b").at(2).str() == "x\n\xC3\xA9");
    CHECK(j.at("c").at("d").number() == 2.5);
    CHECK(Json::parse(j.dump()).dump() == j.dump());
    bool bad = false;
    try { Json::parse("{\"a\":"); } catch (const JsonError&) { bad = true; }
    CHECK(bad);

    CHECK(util::weekStart("2026-11-24") == "2026-11-23");
    CHECK(util::weekStart("2026-11-22") == "2026-11-16");
    CHECK(util::addDays("2026-12-31", 1) == "2027-01-01");
    CHECK(util::addDays("2028-03-01", -1) == "2028-02-29");
    CHECK(util::addMonths("2026-11-24", -11) == "2025-12-01");
    CHECK(util::daysBetween("2026-11-01", "2026-11-24") == 23);
    CHECK(!util::isValidDate("2026-02-30"));
    CHECK(util::money(1999) == "19.99");
    CHECK(util::money(5) == "0.05");
    CHECK(util::csvText("=SUM(A1)") == "'=SUM(A1)");
    CHECK(util::csvText("a,b") == "\"a,b\"");
}

struct Fixture {
    AppConfig config = AppConfig::load(".");
    std::unique_ptr<Database> db;
    std::unique_ptr<UserRepository> users;
    std::unique_ptr<CatalogRepository> catalog;
    std::unique_ptr<ProductRepository> products;
    std::unique_ptr<SaleRepository> sales;
    std::unique_ptr<SettingsRepository> settings;
    std::unique_ptr<ReportRepository> reportData;
    std::unique_ptr<InventoryService> inventory;
    std::unique_ptr<SalesService> salesService;
    std::unique_ptr<UserService> userService;
    std::unique_ptr<AuthService> auth;

    Fixture() {
        db = std::make_unique<SqliteDatabase>(":memory:");
        dbfactory::installSqliteSchema(*db, config);
        demo::seed(*db);
        users = std::make_unique<UserRepository>(*db);
        catalog = std::make_unique<CatalogRepository>(*db);
        products = std::make_unique<ProductRepository>(*db);
        sales = std::make_unique<SaleRepository>(*db);
        settings = std::make_unique<SettingsRepository>(*db);
        reportData = std::make_unique<ReportRepository>(*db);
        inventory = std::make_unique<InventoryService>(*db, *products, *catalog);
        salesService = std::make_unique<SalesService>(*db, *products, *sales, *settings);
        userService = std::make_unique<UserService>(*users);
        auth = std::make_unique<AuthService>(*users);
    }
};

static void testSeedConsistency(Fixture& f) {
    std::cout << "demo data consistency\n";
    CHECK(f.db->scalarInt("SELECT COUNT(*) AS v FROM users") == 4);
    CHECK(f.db->scalarInt("SELECT COUNT(*) AS v FROM products") == 30);
    CHECK(f.db->scalarInt("SELECT COUNT(*) AS v FROM sales") > 200);

    // stock on hand must equal the sum of all its movements, and the last "after" value
    auto rows = f.db->query("SELECT id, quantity FROM products");
    bool allMatch = true;
    for (const auto& r : rows) {
        long long id = r.i64("id");
        long long sum = f.db->scalarInt("SELECT COALESCE(SUM(quantity_change),0) AS v FROM inventory_movements WHERE product_id = ?", {id});
        long long last = f.db->scalarInt("SELECT quantity_after AS v FROM inventory_movements WHERE product_id = ? ORDER BY id DESC LIMIT 1", {id});
        if (sum != r.i64("quantity") || last != r.i64("quantity")) allMatch = false;
    }
    CHECK(allMatch);

    // every sale total equals the sum of its lines, and line subtotals are qty * price
    CHECK(f.db->scalarInt("SELECT COUNT(*) AS v FROM sales s WHERE ABS(s.total_amount - (SELECT SUM(subtotal) FROM sale_items i WHERE i.sale_id = s.id)) > 0.001") == 0);
    CHECK(f.db->scalarInt("SELECT COUNT(*) AS v FROM sale_items WHERE ABS(subtotal - quantity * unit_price) > 0.001") == 0);
    CHECK(f.db->scalarInt("SELECT COUNT(*) AS v FROM sales WHERE status = 'voided'") >= 1);
    CHECK(f.db->scalarInt("SELECT COUNT(*) AS v FROM receipts") == f.db->scalarInt("SELECT COUNT(*) AS v FROM sales"));
    CHECK(f.db->scalarInt("SELECT COUNT(*) AS v FROM products WHERE quantity <= 0") >= 1);
    CHECK(f.db->scalarInt("SELECT COUNT(*) AS v FROM products WHERE quantity > 0 AND quantity <= min_stock") >= 3);
}

static AuthUser login(Fixture& f, const std::string& user, const std::string& pw) { return f.auth->login(user, pw); }

static void testAuthAndRoles(Fixture& f) {
    std::cout << "login and roles\n";
    AuthUser staff = login(f, "staff1", "Staff@123");
    AuthUser admin = login(f, "admin", "Admin@123");
    AuthUser root = login(f, "SuperAdmin", "Super@123");  // case-insensitive username

    CHECK(staff.can("sales.create") && !staff.can("inventory.manage") && !staff.can("reports.view"));
    CHECK(admin.can("inventory.manage") && admin.can("reports.export") && !admin.can("settings.manage"));
    CHECK(root.isSuperAdmin() && root.can("db.manage") && root.can("roles.manage"));

    CHECK_THROWS(f.auth->login("staff1", "wrong"), 401);
    CHECK_THROWS(f.auth->login("nobody", "whatever"), 401);

    // admin cannot touch admins / super admins, staff accounts are fine
    auto superUser = f.users->findByUsername("superadmin");
    CHECK_THROWS(f.userService->resetPassword(admin, superUser->id, "NewPassw0rd"), 403);
    Json newStaff = Json::object();
    newStaff["username"] = "staff9";
    newStaff["full_name"] = "Test Staff";
    newStaff["password"] = "Password1";
    newStaff["role"] = "staff";
    User created = f.userService->create(admin, newStaff);
    CHECK(created.roleCode == "staff");
    newStaff["username"] = "boss2";
    newStaff["role"] = "admin";
    CHECK_THROWS(f.userService->create(admin, newStaff), 403);
    newStaff["username"] = "staff9";
    newStaff["role"] = "staff";
    CHECK_THROWS(f.userService->create(admin, newStaff), 409);  // duplicate username
    newStaff["username"] = "staff10";
    newStaff["password"] = "short";
    CHECK_THROWS(f.userService->create(admin, newStaff), 400);

    // nobody can lock themselves out or remove the last super admin
    Json upd = Json::object();
    upd["full_name"] = "Demo Super Admin";
    upd["role"] = "admin";
    upd["status"] = "active";
    CHECK_THROWS(f.userService->update(root, root.id, upd), 400);
    CHECK_THROWS(f.userService->remove(root, root.id), 400);

    // an account with history is disabled, never deleted
    auto alex = f.users->findByUsername("staff1");
    CHECK(f.userService->remove(root, alex->id) == false);
    CHECK_THROWS(f.auth->login("staff1", "Staff@123"), 403);
    // while a brand new account is really removed
    CHECK(f.userService->remove(root, created.id) == true);

    // role permissions
    auto roles = f.users->roles();
    long long staffRole = 0;
    for (auto& r : roles) if (r.code == "staff") staffRole = r.id;
    CHECK_THROWS(f.userService->setRolePermissions(admin, staffRole, {"inventory.view"}), 403);
    CHECK_THROWS(f.userService->setRolePermissions(root, staffRole, {"db.manage"}), 400);
    f.userService->setRolePermissions(root, staffRole, {"dashboard.view", "inventory.view", "sales.create", "sales.view_own"});
    CHECK(!f.auth->load(f.users->findByUsername("staff2")->id)->can("receipts.print"));
}

static void testInventory(Fixture& f) {
    std::cout << "inventory\n";
    AuthUser admin = login(f, "admin", "Admin@123");
    auto cats = f.catalog->categories();
    CHECK(cats.size() == 9);

    Json body = Json::object();
    body["name"] = "Test Product";
    body["sku"] = "tst-001";
    body["category_id"] = cats[0].id;
    body["purchase_price"] = 1.10;
    body["selling_price"] = 2.35;
    body["min_stock"] = 5;
    body["unit"] = "pc";
    body["quantity"] = 10;
    Product p = f.inventory->create(admin, body);
    CHECK(p.sku == "TST-001" && p.quantity == 10 && p.sellingCents == 235 && p.stockStatus() == "in_stock");

    Json dup = body;
    CHECK_THROWS(f.inventory->create(admin, dup), 409);
    Json noName = body;
    noName["name"] = "";
    noName["sku"] = "TST-002";
    CHECK_THROWS(f.inventory->create(admin, noName), 400);
    Json negative = body;
    negative["sku"] = "TST-003";
    negative["selling_price"] = -1;
    CHECK_THROWS(f.inventory->create(admin, negative), 400);

    // edit keeps the stock figure
    body["name"] = "Test Product Renamed";
    body["selling_price"] = 3.00;
    Product edited = f.inventory->update(admin, p.id, body);
    CHECK(edited.name == "Test Product Renamed" && edited.sellingCents == 300 && edited.quantity == 10);

    // stock adjustments
    Json adj = Json::object();
    adj["mode"] = "remove";
    adj["quantity"] = 6;
    adj["reason"] = "Damaged in storage";
    Product after = f.inventory->adjustStock(admin, p.id, adj);
    CHECK(after.quantity == 4 && after.stockStatus() == "low_stock");
    adj["quantity"] = 99;
    CHECK_THROWS(f.inventory->adjustStock(admin, p.id, adj), 400);   // below zero
    adj["quantity"] = 1;
    adj["reason"] = "";
    CHECK_THROWS(f.inventory->adjustStock(admin, p.id, adj), 400);   // reason required
    adj["mode"] = "set";
    adj["quantity"] = 0;
    adj["reason"] = "Recount";
    CHECK(f.inventory->adjustStock(admin, p.id, adj).stockStatus() == "out_of_stock");
    CHECK(f.inventory->movements(p.id).size() == 4 - 1);  // initial + 2 adjustments

    // filters and sorting
    ProductFilter flt;
    flt.search = "9mm";
    CHECK(f.inventory->list(flt).size() == 3);  // two 9mm boxes and the 7.62x39mm
    flt = ProductFilter();
    for (const auto& c : cats)
        if (c.name == "Handgun Ammunition") flt.categoryId = c.id;
    CHECK(f.inventory->list(flt).size() == 6);
    flt = ProductFilter();
    flt.stock = "out_of_stock";
    CHECK(f.inventory->list(flt).size() >= 2);
    flt = ProductFilter();
    flt.sortBy = "price";
    flt.descending = true;
    auto byPrice = f.inventory->list(flt);
    CHECK(byPrice.front().sellingCents >= byPrice.back().sellingCents);

    // unsold product can be deleted for real, a sold one is archived
    CHECK(f.inventory->remove(admin, p.id) == true);
    CHECK(!f.products->findById(p.id).has_value());
    auto sold = f.products->findBySku("AMM-9MM-115");
    CHECK(f.inventory->remove(admin, sold->id) == false);
    CHECK(f.products->findById(sold->id)->status == "archived");
    f.inventory->restore(admin, sold->id);

    // categories: used ones cannot be deleted
    CatalogService cs(*f.catalog);
    CHECK_THROWS(cs.deleteCategory(cats[0].id), 409);
    Json cat = Json::object();
    cat["name"] = "Temp Category";
    Category tmp = cs.createCategory(cat);
    CHECK_THROWS(cs.createCategory(cat), 409);
    cs.deleteCategory(tmp.id);
}

static void testSales(Fixture& f) {
    std::cout << "sales\n";
    AuthUser staff = login(f, "staff2", "Staff@123");
    AuthUser admin = login(f, "admin", "Admin@123");

    auto pen = f.products->findBySku("AMM-22LR-40");
    long long before = pen->quantity;

    CheckoutRequest req;
    req.lines = {{pen->id, 2}, {pen->id, 1}};  // same product twice is merged
    req.paymentMethod = "Cash";
    req.receivedCents = 5000;
    Sale s = f.salesService->checkout(staff, req);
    CHECK(s.items.size() == 1 && s.items[0].quantity == 3);
    CHECK(s.totalCents == pen->sellingCents * 3);
    CHECK(s.changeCents == 5000 - s.totalCents);
    CHECK(s.transactionNo.find("TXN-") == 0 && s.receiptNo.find("RCP-") == 0);
    CHECK(f.products->findById(pen->id)->quantity == before - 3);

    // validation: not enough cash, too much quantity, empty, negative, unknown payment, archived
    CheckoutRequest bad = req;
    bad.receivedCents = 100;
    CHECK_THROWS(f.salesService->checkout(staff, bad), 400);
    bad = req;
    bad.lines = {{pen->id, before + 100}};
    CHECK_THROWS(f.salesService->checkout(staff, bad), 400);
    bad = req;
    bad.lines.clear();
    CHECK_THROWS(f.salesService->checkout(staff, bad), 400);
    bad = req;
    bad.lines = {{pen->id, -1}};
    CHECK_THROWS(f.salesService->checkout(staff, bad), 400);
    bad = req;
    bad.paymentMethod = "Bitcoin";
    CHECK_THROWS(f.salesService->checkout(staff, bad), 400);
    CHECK_THROWS(SalesService::parseRequest(Json::parse(R"({"items":[{"product_id":1,"quantity":0}]})")), 400);
    CHECK_THROWS(SalesService::parseRequest(Json::parse(R"({"items":[{"product_id":1,"quantity":1.5}]})")), 400);
    // a failed sale leaves no trace
    CHECK(f.products->findById(pen->id)->quantity == before - 3);
    CHECK(f.db->scalarInt("SELECT COUNT(*) AS v FROM sales WHERE transaction_no = ?", {s.transactionNo}) == 1);

    // a mixed sale where the second line fails must roll the first one back
    auto three = f.products->findBySku("AMM-40-180");  // out of stock in the demo data
    long long penNow = f.products->findById(pen->id)->quantity;
    bad = req;
    bad.lines = {{pen->id, 1}, {three->id, 1}};
    CHECK_THROWS(f.salesService->checkout(staff, bad), 400);
    CHECK(f.products->findById(pen->id)->quantity == penNow);

    // card payments ignore the received amount
    CheckoutRequest card;
    card.lines = {{pen->id, 1}};
    card.paymentMethod = "Card";
    Sale cs = f.salesService->checkout(staff, card);
    CHECK(cs.receivedCents == cs.totalCents && cs.changeCents == 0);

    // transaction numbers are unique and sequential within a day
    CHECK(cs.transactionNo != s.transactionNo);

    // staff only see their own sales, admin sees all
    SaleFilter flt;
    for (const auto& sale : f.salesService->list(staff, flt)) CHECK(sale.userId == staff.id);
    CHECK(f.salesService->list(admin, flt).size() > f.salesService->list(staff, flt).size());
    CHECK_THROWS(f.salesService->get(staff, f.sales->list(SaleFilter{"", "", "", "", login(f, "admin", "Admin@123").id, 5})[0].id), 404);

    // void puts the stock back exactly once
    long long beforeVoid = f.products->findById(pen->id)->quantity;
    Sale voided = f.salesService->voidSale(admin, s.id, "Customer changed their mind");
    CHECK(voided.status == "voided");
    CHECK(f.products->findById(pen->id)->quantity == beforeVoid + 3);
    CHECK_THROWS(f.salesService->voidSale(admin, s.id, "again please"), 409);
    CHECK_THROWS(f.salesService->voidSale(admin, cs.id, ""), 400);
}

static void testReportsAndExports(Fixture& f) {
    std::cout << "reports and exports\n";
    AuthUser admin = login(f, "admin", "Admin@123");
    AuthUser staff = login(f, "staff2", "Staff@123");
    ReportService reports(*f.reportData, *f.products);

    Json d = reports.dashboard(admin, "", "");
    CHECK(d.at("inventory").at("total_products").integer() == 30);
    CHECK(d.at("charts").at("daily").size() == 30);
    CHECK(d.at("charts").at("monthly").size() == 12);
    CHECK(d.at("sales").at("total").number() > 0);

    // dashboard totals must match the database
    double dbTotal = f.db->scalarDouble(
        "SELECT COALESCE(SUM(total_amount),0) AS v FROM sales WHERE status='completed' AND created_at >= ? AND created_at < ?",
        {util::addDays(util::today(), -29) + " 00:00:00", util::addDays(util::today(), 1) + " 00:00:00"});
    CHECK(std::abs(d.at("sales").at("total").number() - dbTotal) < 0.005);
    double daySum = 0;
    for (const auto& b : d.at("charts").at("daily").items()) daySum += b.at("total").number();
    CHECK(std::abs(daySum - dbTotal) < 0.01);

    // staff dashboard has no sales numbers
    Json sd = reports.dashboard(staff, "", "");
    CHECK(!sd.has("sales") && !sd.at("charts").has("daily"));

    CHECK_THROWS(reports.dashboard(admin, "2026-12-01", "2026-11-01"), 400);
    CHECK_THROWS(reports.dashboard(admin, "garbage", ""), 400);

    Json week = reports.salesReport("2026-10-01", "2026-11-24", "week");
    CHECK(week.at("series").size() >= 8);
    Json inv = reports.inventoryReport();
    CHECK(inv.at("rows").size() == 30);

    ExportService ex(*f.products, *f.sales);
    CsvFile c1 = ex.inventory();
    CHECK(c1.content.compare(0, 3, "\xEF\xBB\xBF") == 0);
    CHECK(c1.content.find("Product Code,Product Name") != std::string::npos);
    CsvFile c2 = ex.transactions("", "");
    CHECK(c2.content.find("TXN-") != std::string::npos && c2.filename.find("transaction_history_") == 0);
    CsvFile c3 = ex.salesRecords("", "");
    CHECK(c3.content.find("Voided") != std::string::npos);
    CHECK(ex.inventoryReport().content.find("TOTAL") != std::string::npos);
}

int main() {
    try {
        testCrypto();
        testJsonAndDates();
        Fixture f;
        testSeedConsistency(f);
        testAuthAndRoles(f);
        testInventory(f);
        testSales(f);
        testReportsAndExports(f);
    } catch (const std::exception& e) {
        std::cout << "  EXCEPTION: " << e.what() << "\n";
        ++g_failed;
    }
    std::cout << "\n" << g_checks << " checks, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
