#include "sqlite_index.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "db.hpp"

namespace {
struct Shop {
    Database db{":memory:"};
    explicit Shop(bool with_indexes = true) {
        db.exec(R"(CREATE TABLE orders (id INTEGER PRIMARY KEY, customer INTEGER NOT NULL, day TEXT NOT NULL,
                                        state TEXT NOT NULL, total INTEGER NOT NULL);
                   WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i + 1 FROM n WHERE i < 20000)
                   INSERT INTO orders SELECT i, i * 7919 % 500, date('2020-01-01', (i * 104729 % 2200) || ' days'),
                                             iif(i % 400 = 0, 'open', 'done'), i % 97 FROM n)");
        if (with_indexes) db.exec(create_indexes);
    }
    template <class... Values>
    std::vector<long> rows(const std::string& sql, const Values&... values) {
        Statement s(db, sql);
        s.bind(values...);
        std::vector<long> v;
        while (s.step()) v.push_back(static_cast<long>(s.integer(0)));
        return v;
    }
    std::string plan(const std::string& sql) {
        Statement s(db, "EXPLAIN QUERY PLAN " + sql);
        std::string p;
        while (s.step()) p += s.text(3) + "\n";
        return p;
    }
};
void check_plan(const std::string& sql) {
    Shop shop;
    auto plan = shop.plan(sql);
    // Reading a whole index is fine if the index contains only the few rows we need.
    bool small_index = false;
    Statement partial(shop.db, "SELECT name FROM pragma_index_list('orders') WHERE partial");
    while (partial.step()) small_index = small_index || plan.find("INDEX " + partial.text(0)) != std::string::npos;
    INFO("the plan is:\n" << plan);
    CHECK_MESSAGE((small_index || plan.find("SCAN") == std::string::npos), "it still reads everything");
    CHECK_MESSAGE(plan.find("TEMP B-TREE") == std::string::npos, "it still sorts afterwards");
}
}  // namespace

TEST_CASE("newest_of_customer") { check_plan(newest_of_customer); }
TEST_CASE("spent_by_customer") { check_plan(spent_by_customer); }
TEST_CASE("orders_in_year") { check_plan(orders_in_year); }
TEST_CASE("open_orders") { check_plan(open_orders); }

TEST_CASE("there are at most 3 indexes") {
    Shop shop;
    CHECK(shop.rows("SELECT count(*) FROM sqlite_master WHERE type = 'index'")[0] <= 3);
}

TEST_CASE("the results are still right") {
    Shop plain(false), shop;
    for (int customer : {0, 1, 250, 499, 1000}) {
        CAPTURE(customer);
        CHECK(shop.rows(newest_of_customer, customer) == plain.rows("SELECT id FROM orders WHERE customer = ? ORDER BY day DESC, id DESC LIMIT 10", customer));
        CHECK(shop.rows(spent_by_customer, customer) == plain.rows("SELECT sum(total) FROM orders WHERE customer = ?", customer));
    }
    for (std::string year : {"2019", "2020", "2023", "2026", "2027"}) {
        CAPTURE(year);
        CHECK(shop.rows(orders_in_year, year) == plain.rows("SELECT count(*) FROM orders WHERE day LIKE ? || '-%'", year));
    }
    CHECK(shop.rows(open_orders) == plain.rows("SELECT id FROM orders WHERE state = 'open' ORDER BY day, id"));
}

TEST_CASE("the first and the last day of a year belong to it") {
    Shop shop;
    shop.db.exec("DELETE FROM orders; INSERT INTO orders (customer, day, state, total) VALUES "
                 "(1, '2024-12-31', 'done', 1), (1, '2025-01-01', 'done', 1), (1, '2025-12-31', 'done', 1), (1, '2026-01-01', 'done', 1)");
    CHECK(shop.rows(orders_in_year, "2025") == std::vector<long>{2});
}
