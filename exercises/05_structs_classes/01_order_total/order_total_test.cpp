#include "order_total.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

TEST_CASE("a new item is there once and costs nothing") {
    Item item;
    CHECK(item.quantity == 1);
    CHECK(item.price_cents == 0);
}

TEST_CASE("the total counts every piece") {
    const Order order{"Ada", {{"Tea", 250, 2}, {"Scone", 325, 1}}};
    CHECK(total(order) == 825);
}

TEST_CASE("an item without a quantity counts once") {
    Item cake;
    cake.name = "Cake";
    cake.price_cents = 400;
    CHECK(total(Order{"Bob", {cake, cake}}) == 800);
}

TEST_CASE("an empty order costs nothing") {
    CHECK(total(Order{"Eve", {}}) == 0);
}

TEST_CASE("most_expensive compares the price of one piece") {
    const Order order{"Ada", {{"Tea", 250, 10}, {"Cake", 400, 1}, {"Water", 100, 50}}};
    CHECK(most_expensive(order).name == "Cake");
    CHECK(most_expensive(order).price_cents == 400);
}

TEST_CASE("the first of equally expensive items wins") {
    CHECK(most_expensive(Order{"Ada", {{"Tea", 1, 1}, {"Cocoa", 300, 1}, {"Latte", 300, 1}}}).name == "Cocoa");
}

TEST_CASE("the most expensive item of nothing has no name and costs 0") {
    const Item nothing = most_expensive(Order{"Eve", {}});
    CHECK(nothing.name == "");
    CHECK(nothing.price_cents == 0);
}
