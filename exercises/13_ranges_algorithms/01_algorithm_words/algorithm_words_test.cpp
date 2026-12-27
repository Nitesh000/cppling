#include "algorithm_words.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {
const std::vector<Order> orders{
    {"Ada", 1999, true}, {"Ben", 500, false}, {"Cleo", 7000, true}, {"Ben", 7000, false}, {"Ada", 1, false},
};
const std::vector<Order> none;
}  // namespace

TEST_CASE("unpaid orders are counted") {
    CHECK(count_unpaid(orders) == 3);
    CHECK_MESSAGE(count_unpaid(none) == 0, "no orders, so none of them is unpaid");
}

TEST_CASE("one open order is enough for all_paid to say no") {
    CHECK_FALSE(all_paid(orders));
    CHECK(all_paid({{"Ada", 5, true}, {"Ben", 6, true}}));
    CHECK_FALSE(all_paid({{"Ada", 5, true}, {"Ben", 6, false}}));
    CHECK_MESSAGE(all_paid(none), "without orders nothing is open");
}

TEST_CASE("all orders are added up") {
    CHECK(total_cents(orders) == 16500);
    CHECK(total_cents(none) == 0);
}

TEST_CASE("the total may be bigger than an int") {
    const std::vector<Order> ships{{"Navy", 2'000'000'000, true}, {"Navy", 2'000'000'000, true}};
    CHECK_MESSAGE(total_cents(ships) == 4'000'000'000, "in which type does your sum calculate?");
}

TEST_CASE("the first order of a customer is found") {
    const auto ben = first_order_of(orders, "Ben");
    REQUIRE_MESSAGE(ben.has_value(), "Ben has two orders");
    CHECK_MESSAGE(ben->cents == 500, "Ben's first order was the one for 500 cents");
}

TEST_CASE("a customer without orders gives an empty optional") {
    CHECK_FALSE(first_order_of(orders, "Zoe").has_value());
    CHECK_FALSE(first_order_of(none, "Ada").has_value());
}

TEST_CASE("the biggest spender has the most expensive single order") {
    CHECK_MESSAGE(biggest_spender(orders) == "Cleo", "Cleo and Ben both have an order of 7000, and Cleo's came first");
    CHECK_MESSAGE(biggest_spender(none) == "", "without orders there is no spender, and nothing to dereference");
}
