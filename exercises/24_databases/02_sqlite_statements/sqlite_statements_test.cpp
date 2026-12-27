#include "sqlite_statements.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {
const std::string table = "CREATE TABLE books (title TEXT NOT NULL, year INTEGER NOT NULL, author TEXT)";
template <class F>
int code_of(F f) {
    try {
        f();
    } catch (const SqlError& e) {
        return e.code();
    }
    return 0;
}
}  // namespace

TEST_CASE("rows come one after the other") {
    Database db(":memory:");
    Statement s(db, "VALUES (1, 'one'), (2, 'two')");
    REQUIRE(s.step());
    CHECK(s.integer(0) == 1);
    CHECK(s.text(1) == "one");
    REQUIRE(s.step());
    CHECK(s.integer(0) == 2);
    CHECK(s.text(1) == "two");
    CHECK(!s.step());
}

TEST_CASE("values survive the journey") {
    Database db(":memory:");
    Statement s(db, "SELECT ?, ?, ?, ?");
    s.bind(1, std::int64_t{9'000'000'000'000'000'000});
    s.bind(2, "it's \"fine\"; DROP TABLE books --");
    s.bind(3, std::nullopt);
    s.bind(4, std::string_view("a\0b", 3));
    REQUIRE(s.step());
    CHECK(s.integer(0) == 9'000'000'000'000'000'000);
    CHECK(s.text(1) == "it's \"fine\"; DROP TABLE books --");
    CHECK_MESSAGE(s.text(2) == std::nullopt, "NULL isn't the same as an empty text");
    CHECK_MESSAGE(s.text(3) == std::string("a\0b", 3), "a text may contain a zero byte: use the length");
}

TEST_CASE("an empty text is not NULL") {
    Database db(":memory:");
    Statement s(db, "SELECT ?");
    s.bind(1, std::string_view());
    REQUIRE(s.step());
    CHECK(s.text(0) == "");
}

TEST_CASE("the text may be gone before the statement runs") {
    Database db(":memory:");
    Statement s(db, "SELECT ?");
    {
        std::string temporary = "a text that is long enough to live on the heap";
        s.bind(1, temporary);
    }
    REQUIRE(s.step());
    CHECK(s.text(0) == "a text that is long enough to live on the heap");
}

TEST_CASE("a statement runs again after reset") {
    Database db(":memory:");
    Statement s(db, "SELECT ? + 1");
    for (std::int64_t n : {1, 5, 7}) {
        s.bind(1, n);
        REQUIRE(s.step());
        CHECK(s.integer(0) == n + 1);
        s.reset();
    }
}

TEST_CASE("errors become exceptions") {
    Database db(":memory:");
    db.exec("CREATE TABLE t (n INTEGER UNIQUE); INSERT INTO t VALUES (1)");
    CHECK(code_of([&] { Statement s(db, "SELEKT 1"); }) == SQLITE_ERROR);
    Statement s(db, "INSERT INTO t VALUES (?)");
    CHECK_MESSAGE(code_of([&] { s.bind(2, 5); }) == SQLITE_RANGE, "there is only one gap");
    s.bind(1, 1);
    CHECK(code_of([&] { s.step(); }) == SQLITE_CONSTRAINT);
}

TEST_CASE("adding and finding books") {
    Database db(":memory:");
    db.exec(table);
    Book a{"Emma", 1815, "Jane Austen"}, b{"Beowulf", 1000, std::nullopt}, c{"Alice", 1865, "Lewis Carroll"}, d{"Walden", 1815, ""};
    add_books(db, {a, b, c, d});
    CHECK((books_since(db, 0) == std::vector<Book>{b, a, d, c}));
    CHECK((books_since(db, 1815) == std::vector<Book>{a, d, c}));
    CHECK(books_since(db, 1900).empty());
}

TEST_CASE("add_books prepares its statement once") {
    Database db(":memory:");
    db.exec(table);
    static int prepared;
    prepared = 0;
    sqlite3_set_authorizer(db.get(), [](void*, int action, const char*, const char*, const char*, const char*) {
        if (action == SQLITE_INSERT) ++prepared;
        return SQLITE_OK;
    }, nullptr);
    add_books(db, std::vector<Book>(50, Book{"Emma", 1815, "Jane Austen"}));
    CHECK(prepared == 1);
    CHECK(books_since(db, 0).size() == 50);
}

TEST_CASE("no statement stays behind") {
    Database db(":memory:");
    db.exec(table);
    add_books(db, {{"Emma", 1815, "Jane Austen"}});
    { Statement s(db, "SELECT 1"); }
    CHECK_MESSAGE(sqlite3_next_stmt(db.get(), nullptr) == nullptr, "a statement was never finalized");
}
