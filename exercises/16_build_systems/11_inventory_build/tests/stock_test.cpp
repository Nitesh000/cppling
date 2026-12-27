#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "inventory/report.hpp"
#include "inventory/stock.hpp"

TEST_CASE("the value of the stock") {
    inventory::Stock stock;
    CHECK(stock.value().cents == 0);
    stock.add("lamp", 3, {1999});
    CHECK(inventory::to_string(stock.value()) == "59.97");
    CHECK_FALSE(stock.remove("lamp", 4));
    CHECK(stock.remove("lamp", 3));
    CHECK(stock.items().empty());
}

TEST_CASE("the report") {
    inventory::Stock stock;
    stock.add("chair", 2, {4905});
    CHECK(inventory::report(stock) == "2 x chair at 49.05\ntotal: 98.10\n");
}
