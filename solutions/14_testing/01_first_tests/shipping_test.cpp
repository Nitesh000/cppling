// first_tests: solution

#include "shipping.hpp"

#include <doctest/doctest.h>

#include <stdexcept>

// One test case per rule. When one fails, its name alone tells you which rule is
// broken, before you read any code.

TEST_CASE("a small basket pays the full shipping cost") {
    // Values at both ends of the group. One in the middle adds nothing.
    CHECK(shipping_cost(0) == 499);
    CHECK(shipping_cost(1999) == 499);
}

TEST_CASE("from 20 euros shipping is cheaper") {
    CHECK(shipping_cost(2000) == 299);
    CHECK(shipping_cost(4999) == 299);
}

TEST_CASE("from 50 euros shipping is free") {
    CHECK(shipping_cost(5000) == 0);
    // Far away from the border too, in case somebody adds an upper limit.
    CHECK(shipping_cost(1'000'000) == 0);
}

TEST_CASE("a negative basket is refused") {
    // -1 is the border here. The zero in the first test is its other side.
    CHECK_THROWS_AS(shipping_cost(-1), std::invalid_argument);
}
