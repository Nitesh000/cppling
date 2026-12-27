#include "sqlite_open.hpp"

#include <doctest/doctest.h>
#include <unistd.h>

#include <filesystem>
#include <string>
#include <type_traits>
#include <utility>

namespace {
namespace fs = std::filesystem;
struct TempDir {
    fs::path path = fs::temp_directory_path() / ("cppling_open_" + std::to_string(::getpid()));
    TempDir() { fs::create_directories(path); }
    ~TempDir() { fs::remove_all(path); }
};
int count(Database& db, const std::string& table) {
    REQUIRE_MESSAGE(db.get() != nullptr, "the database isn't open");
    int n = -1;
    std::string sql = "SELECT count(*) FROM " + table;
    sqlite3_exec(db.get(), sql.c_str(), [](void* out, int, char** row, char**) { return *static_cast<int*>(out) = std::stoi(row[0]), 0; }, &n, nullptr);
    return n;
}
template <class F>
SqlError error_of(F f) {
    try {
        f();
    } catch (const SqlError& e) {
        return e;
    }
    return {0, "(no SqlError was thrown)"};
}
}  // namespace

TEST_CASE("exec creates tables and rows") {
    Database db(":memory:");
    db.exec("CREATE TABLE notes (id INTEGER PRIMARY KEY, text TEXT); INSERT INTO notes (text) VALUES ('a'), ('b')");
    CHECK(count(db, "notes") == 2);
    CHECK(db.last_id() == 2);
}

TEST_CASE("a file keeps the data") {
    TempDir dir;
    auto file = (dir.path / "notes.db").string();
    {
        Database db(file);
        db.exec("CREATE TABLE notes (text TEXT); INSERT INTO notes VALUES ('still here')");
    }
    Database again(file);
    CHECK(count(again, "notes") == 1);
}

TEST_CASE("wrong SQL throws, with the reason") {
    Database db(":memory:");
    auto e = error_of([&] { db.exec("SELECT * FROM missing"); });
    CHECK(e.code() == SQLITE_ERROR);
    CHECK(std::string(e.what()) == "no such table: missing");
    db.exec("CREATE TABLE t (n INTEGER UNIQUE); INSERT INTO t VALUES (1)");
    CHECK(error_of([&] { db.exec("INSERT INTO t VALUES (1)"); }).code() == SQLITE_CONSTRAINT);
    CHECK_MESSAGE(count(db, "t") == 1, "the database can still be used after an error");
}

TEST_CASE("a file that cannot be opened") {
    auto e = error_of([] { Database db("/no/such/folder/notes.db"); });
    CHECK(e.code() == SQLITE_CANTOPEN);
    CHECK(std::string(e.what()) == "unable to open database file");
}

TEST_CASE("a Database can be moved, not copied") {
    CHECK_MESSAGE(!std::is_copy_constructible_v<Database>, "two owners would close the same database twice");
    CHECK(!std::is_copy_assignable_v<Database>);
    REQUIRE(std::is_nothrow_move_constructible_v<Database>);
    REQUIRE(std::is_nothrow_move_assignable_v<Database>);
    Database a(":memory:");
    a.exec("CREATE TABLE t (n)");
    Database b(std::move(a));
    CHECK(count(b, "t") == 0);
    CHECK_MESSAGE(a.get() == nullptr, "the old object must not keep the pointer");
    Database c(":memory:");
    c = std::move(b);
    CHECK(count(c, "t") == 0);
}

TEST_CASE("nothing stays open, and no memory is lost") {
    auto before = sqlite3_memory_used();
    {
        Database a(":memory:");
        a.exec("CREATE TABLE t (n)");
        CHECK_MESSAGE(sqlite3_memory_used() > before, "nothing was opened at all");
        Database b(std::move(a));
        Database c(":memory:");
        c.exec("CREATE TABLE t (n)");
        c = std::move(b);
        error_of([&] { c.exec("nonsense"); });
        error_of([] { Database db("/no/such/folder/notes.db"); });
    }
    CHECK_MESSAGE(sqlite3_memory_used() == before, "SQLite still holds " << sqlite3_memory_used() - before << " bytes: something wasn't closed");
}
