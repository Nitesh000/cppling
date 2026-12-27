#include "sqlite_migrations.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <vector>

namespace {
const std::vector<Migration> steps{
    {1, "create users", "CREATE TABLE users (name TEXT)"},
    {2, "add email", "ALTER TABLE users ADD COLUMN email TEXT; UPDATE users SET email = name || '@example.org'"},
    {3, "add notes", "CREATE TABLE notes (text TEXT); INSERT INTO notes VALUES ('welcome')"},
};
std::vector<Migration> first(std::size_t n) { return {steps.begin(), steps.begin() + static_cast<std::ptrdiff_t>(n)}; }
long number(Database& db, const std::string& sql) {
    Statement s(db, sql);
    REQUIRE(s.step());
    return static_cast<long>(s.integer(0));
}
long tables(Database& db) { return number(db, "SELECT count(*) FROM sqlite_master WHERE type = 'table'"); }
bool open_transaction(Database& db) { return sqlite3_get_autocommit(db.get()) == 0; }
}  // namespace

TEST_CASE("a new database runs everything, once") {
    Database db(":memory:");
    CHECK(schema_version(db) == 0);
    CHECK(migrate(db, steps) == 3);
    CHECK(schema_version(db) == 3);
    CHECK(tables(db) == 2);
    CHECK_MESSAGE(migrate(db, steps) == 0, "the second start has nothing to do");
    CHECK(number(db, "SELECT count(*) FROM notes") == 1);
    CHECK(migrate(db, {}) == 0);
}

TEST_CASE("an old database runs only what is missing, and keeps its data") {
    Database db(":memory:");
    CHECK(migrate(db, first(1)) == 1);
    db.exec("INSERT INTO users VALUES ('ada')");
    CHECK(migrate(db, steps) == 2);
    CHECK(schema_version(db) == 3);
    CHECK(number(db, "SELECT count(*) FROM users WHERE email = 'ada@example.org'") == 1);
}

TEST_CASE("a migration that fails in the middle leaves nothing behind") {
    Database db(":memory:");
    auto broken = first(2);
    broken.push_back({3, "shiny new feature", "CREATE TABLE half (n); INSERT INTO nowhere VALUES (1)"});
    int version = 0;
    std::string text;
    try {
        migrate(db, broken);
    } catch (const MigrationError& e) {
        version = e.version();
        text = e.what();
    }
    CHECK_MESSAGE(version == 3, "expected a MigrationError for version 3");
    CHECK_MESSAGE(text.find("shiny new feature") != std::string::npos, "the text should contain the name of the migration, but it is: " << text);
    CHECK_MESSAGE(text.find("nowhere") != std::string::npos, "the text should also contain the reason, but it is: " << text);
    CHECK_MESSAGE(schema_version(db) == 2, "the first two worked and stay");
    CHECK_MESSAGE(number(db, "SELECT count(*) FROM sqlite_master WHERE name = 'half'") == 0, "half of the failed migration is still there");
    CHECK(!open_transaction(db));
    CHECK_MESSAGE(migrate(db, steps) == 1, "after a correction it goes on from there");
}

TEST_CASE("a database from the future is left alone") {
    Database db(":memory:");
    REQUIRE(migrate(db, steps) == 3);
    CHECK_THROWS_AS(migrate(db, first(2)), std::runtime_error);
    CHECK(schema_version(db) == 3);
}

TEST_CASE("a list with a wrong order or a gap is refused before anything happens") {
    for (auto list : std::vector<std::vector<Migration>>{{steps[1], steps[0]}, {steps[0], steps[2]}, {steps[0], steps[0]}, {{0, "zero", ""}}, {steps[1]}}) {
        CAPTURE(list[0].version);
        Database db(":memory:");
        CHECK_THROWS_AS(migrate(db, list), std::invalid_argument);
        CHECK(tables(db) == 0);
    }
}
