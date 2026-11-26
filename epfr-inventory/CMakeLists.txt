build\epfr_inventory.execmake_minimum_required(VERSION 3.16)
project(epfr_inventory VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(EPFR_WITH_MYSQL "Build the MySQL/MariaDB driver (needs MySQL Connector/C++)" OFF)
set(MYSQLCPPCONN_ROOT "" CACHE PATH "Folder where MySQL Connector/C++ is installed")

# ---------------------------------------------------------------------------
# SQLite (local demo database). Uses the system copy when there is one, otherwise
# downloads the official amalgamation from sqlite.org while configuring.
# ---------------------------------------------------------------------------
find_package(SQLite3 QUIET)
if(SQLite3_FOUND)
    set(EPFR_SQLITE_TARGET SQLite::SQLite3)
else()
    include(FetchContent)
    FetchContent_Declare(sqlite_amalgamation
        URL https://www.sqlite.org/2024/sqlite-amalgamation-3460000.zip)
    FetchContent_MakeAvailable(sqlite_amalgamation)
    add_library(sqlite3_local STATIC ${sqlite_amalgamation_SOURCE_DIR}/sqlite3.c)
    target_include_directories(sqlite3_local PUBLIC ${sqlite_amalgamation_SOURCE_DIR})
    if(UNIX)
        target_link_libraries(sqlite3_local PUBLIC ${CMAKE_DL_LIBS})
        find_package(Threads REQUIRED)
        target_link_libraries(sqlite3_local PUBLIC Threads::Threads)
    endif()
    set(EPFR_SQLITE_TARGET sqlite3_local)
endif()

# ---------------------------------------------------------------------------
# Sources
# ---------------------------------------------------------------------------
set(EPFR_SOURCES
    src/app/Application.cpp
    src/app/WindowLauncher.cpp
    src/config/AppConfig.cpp
    src/core/Crypto.cpp
    src/core/Json.cpp
    src/core/Util.cpp
    src/db/Database.cpp
    src/db/DatabaseFactory.cpp
    src/db/MySqlDatabase.cpp
    src/db/SqliteDatabase.cpp
    src/models/Models.cpp
    src/repositories/CatalogRepository.cpp
    src/repositories/ProductRepository.cpp
    src/repositories/ReportRepository.cpp
    src/repositories/SaleRepository.cpp
    src/repositories/SettingsRepository.cpp
    src/repositories/UserRepository.cpp
    src/services/AuthService.cpp
    src/services/CatalogService.cpp
    src/services/DemoSeeder.cpp
    src/services/ExportService.cpp
    src/services/InventoryService.cpp
    src/services/ReportService.cpp
    src/services/SalesService.cpp
    src/services/SettingsService.cpp
    src/services/UserService.cpp
    src/controllers/ApiContext.cpp
    src/controllers/AuthController.cpp
    src/controllers/CatalogController.cpp
    src/controllers/InventoryController.cpp
    src/controllers/ReportController.cpp
    src/controllers/SalesController.cpp
    src/controllers/SettingsController.cpp
    src/controllers/UserController.cpp
    src/http/HttpServer.cpp
    src/http/Router.cpp
    src/http/SessionStore.cpp
)

add_library(epfr_core STATIC ${EPFR_SOURCES})
target_include_directories(epfr_core PUBLIC src)
target_link_libraries(epfr_core PUBLIC ${EPFR_SQLITE_TARGET})

find_package(Threads REQUIRED)
target_link_libraries(epfr_core PUBLIC Threads::Threads)

if(WIN32)
    target_link_libraries(epfr_core PUBLIC ws2_32 bcrypt shell32)
    target_compile_definitions(epfr_core PUBLIC _WIN32_WINNT=0x0601)
endif()

if(MSVC)
    target_compile_options(epfr_core PRIVATE /W3 /utf-8)
else()
    target_compile_options(epfr_core PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

# ---------------------------------------------------------------------------
# Optional MySQL / MariaDB driver
# ---------------------------------------------------------------------------
if(EPFR_WITH_MYSQL)
    find_path(MYSQLCPPCONN_INCLUDE_DIR mysql_driver.h
        HINTS "${MYSQLCPPCONN_ROOT}/include" "${MYSQLCPPCONN_ROOT}/include/jdbc"
        PATH_SUFFIXES jdbc mysql-connector-c++ mysql)
    find_library(MYSQLCPPCONN_LIBRARY NAMES mysqlcppconn mysqlcppconn-static
        HINTS "${MYSQLCPPCONN_ROOT}/lib64" "${MYSQLCPPCONN_ROOT}/lib" "${MYSQLCPPCONN_ROOT}/lib64/vs14")
    if(NOT MYSQLCPPCONN_INCLUDE_DIR OR NOT MYSQLCPPCONN_LIBRARY)
        message(FATAL_ERROR
            "EPFR_WITH_MYSQL is ON but MySQL Connector/C++ was not found.\n"
            "Set -DMYSQLCPPCONN_ROOT=<install folder> (the one that contains include/ and lib64/).")
    endif()
    target_compile_definitions(epfr_core PUBLIC EPFR_WITH_MYSQL=1)
    target_include_directories(epfr_core PUBLIC ${MYSQLCPPCONN_INCLUDE_DIR})
    target_link_libraries(epfr_core PUBLIC ${MYSQLCPPCONN_LIBRARY})
endif()

add_executable(epfr_inventory src/main.cpp)
target_link_libraries(epfr_inventory PRIVATE epfr_core)

# ---------------------------------------------------------------------------
# Tests (plain executables, no framework needed)
# ---------------------------------------------------------------------------
enable_testing()
add_executable(epfr_tests tests/run_tests.cpp)
target_link_libraries(epfr_tests PRIVATE epfr_core)
add_test(NAME epfr_tests COMMAND epfr_tests WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

# ---------------------------------------------------------------------------
# "cmake --install build --prefix dist" produces a folder that can be copied to another PC
# ---------------------------------------------------------------------------
install(TARGETS epfr_inventory RUNTIME DESTINATION .)
install(DIRECTORY web database DESTINATION .)
install(FILES config/database.ini config/database.ini.example DESTINATION config)
install(FILES README.md DESTINATION .)
