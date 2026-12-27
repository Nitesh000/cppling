#include "sqlite_n_plus_one.hpp"

#include <doctest/doctest.h>

#include <string>
#include <string_view>
#include <vector>

namespace {
struct Fixture {
    Database db{":memory:"};
    int queries = 0;
    Fixture() {
        db.exec(R"(CREATE TABLE authors (id INTEGER PRIMARY KEY, name TEXT NOT NULL);
                   CREATE TABLE books (id INTEGER PRIMARY KEY, author INTEGER NOT NULL REFERENCES authors(id),
                                       title TEXT NOT NULL, sold INTEGER NOT NULL))");
        // SQLite calls this at the start of each statement.
        sqlite3_trace_v2(db.get(), SQLITE_TRACE_STMT, [](unsigned, void* self, void*, void* text) {
            std::string_view sql(static_cast<const char*>(text));
            if (!sql.starts_with("--") && !sql.starts_with("BEGIN") && !sql.starts_with("COMMIT")) ++static_cast<Fixture*>(self)->queries;
            return 0;
        }, this);
    }
    void small() {
        db.exec(R"(INSERT INTO authors VALUES (1, 'Mann'), (2, 'Austen'), (3, 'Nobody'), (4, 'Mann');
                   INSERT INTO books (author, title, sold) VALUES (2, 'Persuasion', 10), (1, 'Buddenbrooks', 30), (2, 'Emma', 15),
                                                                  (4, 'Zauberberg', 25), (4, 'Untertan', 0))");
        queries = 0;
    }
    void large() {
        db.exec(R"(WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i + 1 FROM n WHERE i < 200)
                   INSERT INTO authors SELECT i, 'author ' || i FROM n;
                   WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i + 1 FROM n WHERE i < 600)
                   INSERT INTO books (author, title, sold) SELECT i % 200 + 1, 'book ' || i, i FROM n)");
        queries = 0;
    }
};
}  // namespace

TEST_CASE_FIXTURE(Fixture, "catalogue: the result") {
    CHECK(catalogue(db).empty());
    small();
    CHECK((catalogue(db) == std::vector<Author>{{"Austen", {"Emma", "Persuasion"}}, {"Mann", {"Buddenbrooks"}}, {"Mann", {"Untertan", "Zauberberg"}}, {"Nobody", {}}}));
}

TEST_CASE_FIXTURE(Fixture, "catalogue: one query") {
    large();
    CHECK(catalogue(db).size() == 200);
    CHECK_MESSAGE(queries <= 1, "for 200 authors, the database was asked " << queries << " times");
}

TEST_CASE_FIXTURE(Fixture, "top_authors: the result") {
    CHECK(top_authors(db, 3).empty());
    small();
    CHECK((top_authors(db, 3) == std::vector<Sales>{{"Mann", 30}, {"Austen", 25}, {"Mann", 25}}));
    auto all = top_authors(db, 10);
    REQUIRE(all.size() == 4);
    CHECK_MESSAGE((all[3] == Sales{"Nobody", 0}), "no books means 0 copies");
}

TEST_CASE_FIXTURE(Fixture, "top_authors: one query") {
    large();
    CHECK(top_authors(db, 5).size() == 5);
    CHECK_MESSAGE(queries <= 1, "for 200 authors, the database was asked " << queries << " times");
}

TEST_CASE_FIXTURE(Fixture, "add_books") {
    small();
    CHECK(add_books(db, 3, {"First", "It's the second"}) == 7);
    CHECK((catalogue(db).back() == Author{"Nobody", {"First", "It's the second"}}));
    CHECK_MESSAGE(add_books(db, 3, {}) == 7, "an empty list adds nothing");
    std::vector<std::string> many(1000, "Copy");
    queries = 0;
    CHECK(add_books(db, 1, many) == 1007);
    CHECK_MESSAGE(queries <= 2, "for 1000 books, the database was asked " << queries << " times");
    Statement s(db, "SELECT count(*) FROM books WHERE author = 1 AND sold = 0 AND title = 'Copy'");
    s.step();
    CHECK(s.integer(0) == 1000);
}
