#include "break_continue.hpp"

#include <doctest/doctest.h>

#include <vector>

TEST_CASE("a sale adds up its prices") {
    CHECK(sale_total({5, 10}) == 15);
    CHECK_MESSAGE(sale_total({}) == 0, "no prices, no total");
}

TEST_CASE("a mistake is skipped, but the sale goes on") {
    CHECK(sale_total({5, -2, 10}) == 15);
    CHECK(sale_total({-7, -1}) == 0);
}

TEST_CASE("a 0 ends the sale") {
    CHECK(sale_total({5, -2, 10, 0, 99}) == 15);
    CHECK(sale_total({0, 3}) == 0);
}

TEST_CASE("smallest_divisor finds the first number that fits") {
    CHECK(smallest_divisor(8) == 2);
    CHECK(smallest_divisor(15) == 3);
    CHECK(smallest_divisor(49) == 7);
}

TEST_CASE("a prime number is only divided by itself") {
    CHECK(smallest_divisor(2) == 2);
    CHECK(smallest_divisor(7) == 7);
    CHECK(smallest_divisor(97) == 97);
}

TEST_CASE("has_pair finds two numbers with the right sum") {
    CHECK(has_pair({1, 4, 6}, 10));
    CHECK_MESSAGE(has_pair({9, 2, 3, 1}, 10), "the first and the last number are a pair too: 9 + 1");
    CHECK_MESSAGE(has_pair({5, 5}, 10), "5 and 5 are at different places, so they count");
}

TEST_CASE("has_pair says no when there is no pair") {
    CHECK_FALSE(has_pair({1, 2, 3}, 10));
    CHECK_FALSE(has_pair({}, 0));
}

TEST_CASE("has_pair never uses the same place twice") {
    CHECK_FALSE_MESSAGE(has_pair({5, 1}, 10), "there is only one 5");
    CHECK_FALSE_MESSAGE(has_pair({1, 5, 2}, 10), "there is only one 5");
}
