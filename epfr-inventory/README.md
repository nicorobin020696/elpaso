# El Paso Firing Range - Inventory Management System (Demo)

A local inventory and point-of-sale system for the range store. It runs on one
computer, opens in its own window, and keeps everything on that machine.
The program is written in C++; the screens are plain HTML/CSS/JavaScript that the
program serves to itself (only reachable from `127.0.0.1`, never from the network).

This is the **demo version**: it ships with fictional products, users and sales so
every screen has something to show. It is ready to connect to MySQL/MariaDB
(HeidiSQL) - see "Connecting to MySQL / MariaDB" below.

## What is inside

| Module | What it does |
|---|---|
| Dashboard | Totals, low/out-of-stock counts, daily/weekly/monthly sales, top sellers, stock by category. Date filter at the top. |
| Inventory | Add, edit, archive/restore, delete products. Search, filter, sort. Stock in/out/set with a reason. Full stock-movement history. Product image upload. |
| Categories / Suppliers | Add, edit, delete (blocked or archived when in use). |
| Sales / Transactions | Pick products, check the cart, confirm, done. Stock is deducted automatically. |
| Sales History | Every transaction, filters, void (puts the stock back). |
| Receipts | Auto-generated, printable, reprintable. Uses the company details from System Settings. |
| Reports & Analytics | Sales and inventory reports, print and CSV export. |
| User Management | Accounts and a roles/permissions table. |
| System Settings | Company and receipt details, database connection. |

Roles: **Staff** (sell, look up stock, own history), **Admin** (everything day-to-day,
reports, staff accounts), **Super Admin** (also roles, company settings, database).

## Demo accounts

| Role | Username | Password |
|---|---|---|
| Super Admin | `superadmin` | `Super@123` |
| Admin | `admin` | `Admin@123` |
| Staff | `staff1`, `staff2` | `Staff@123` |

Change or remove these before using the system for real.

## Requirements

- A C++17 compiler: Visual Studio 2022 (MSVC) or MinGW-w64 on Windows, GCC/Clang on Linux
- CMake 3.16 or newer
- Internet access on the first build only (CMake downloads the SQLite source from sqlite.org)
- A browser: Microsoft Edge or Chrome is used for the app window on Windows
- Optional, only for MySQL: MySQL Connector/C++ (the JDBC-style one, 8.x) and a MySQL or MariaDB server

## Build and run

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Run it from the project folder (the one that contains `web/`, `config/` and `database/`):

```
build/epfr_inventory            # Linux
build\Release\epfr_inventory.exe   # Windows with Visual Studio
```

On the first start it creates `data/epfr_demo.db` and fills it with demo data (a few
seconds), then opens the window. If no window appears, open `http://127.0.0.1:8765`
in a browser. Keep the console window open while using the system; closing it stops
the program.

Options: `--no-window`, `--port <n>`, `--root <folder>`, `--reset-demo`, `--help`.

Run the automated checks from the project folder with `build/epfr_tests` (about 280 checks on the crypto,
database rules, sales, stock and reports).

## The logo

Copy the company logo to `web/assets/logo.png` (`.jpg`, `.svg` or `.webp` also work)
and refresh. It shows on the login page, the top bar and the receipts. Until then a
placeholder is shown.

## Company and receipt details

The address, phone, e-mail, website and tax ID are placeholders on purpose. Sign in as
Super Admin and fill them in under **System Settings > Company & receipt**; the preview
beside the form shows how the receipt will look.

## Connecting to MySQL / MariaDB

1. Create the database and tables with HeidiSQL: open `database/mysql/01_schema.sql`
   (File > Load SQL file) and run it. It creates the `epfr_inventory` database, all
   tables, the three roles, their permissions and the default settings.
2. For demo data, run `database/mysql/02_sample_data.sql` afterwards. Skip this for a
   real installation.
3. Create a MySQL user for the program (do not use `root`) with rights on `epfr_inventory` only.
4. Build with the MySQL driver:
   ```
   cmake -S . -B build -DEPFR_WITH_MYSQL=ON -DMYSQLCPPCONN_ROOT="C:/path/to/mysql-connector-c++"
   cmake --build build --config Release
   ```
5. Copy `config/database.ini.example` to `config/database.ini`, fill in host, user,
   database name and password (or leave the password empty and set the
   `EPFR_DB_PASSWORD` environment variable), then restart. Super Admins can also use
   **System Settings > Database connection** to test and save these values.

No credentials are written into the source code; they only live in `config/database.ini`.

## Folder layout

```
src/          C++ code: core, config, db, models, repositories, services, controllers, http, app
web/          screens (index.html, css/, js/, assets/)
database/     sqlite/schema.sql and mysql/01_schema.sql, 02_sample_data.sql
config/       database.ini (and the MySQL example)
tests/        run_tests.cpp
tools/        export_sample_data.py (rebuilds 02_sample_data.sql from the demo database)
```

## Limitations (please read)

- **The MySQL driver has not been compiled or run against a real server.** It is written
  against Connector/C++ and uses the same SQL as the SQLite version, which *is* tested,
  but expect to fix small things on the first real connection. The MySQL SQL files were
  also not executed on a MySQL server.
- Only the Linux build was compiled and tested during development. The Windows build
  (Winsock code paths, window launcher) is untested.
- The screens were checked in headless Chrome. Printing uses the browser's print dialog,
  so the paper size and printer are chosen there (receipts are laid out for 80 mm paper).
- Single store, single computer. It binds to `127.0.0.1`; multiple computers on a network
  are not supported in this version.
- Prices are in one currency (USD by default; the symbol can be changed in settings).
- The demo data is fictional. Real products, prices and stock levels must be entered or imported.
