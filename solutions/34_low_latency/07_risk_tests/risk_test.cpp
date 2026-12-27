// risk_tests: solution

#include "risk.hpp"

#include <doctest/doctest.h>

#include <cstdint>

namespace {
// Small round numbers that are easy to check in your head. The value limit is so high
// that it never disturbs the other tests.
const Limits limits{.max_quantity = 100, .max_value = 1'000'000'000, .max_position = 500, .max_distance_percent = 10};

Verdict buy(std::int64_t quantity, std::int64_t price, std::int64_t position = 0, Limits l = limits) {
    return check_order({true, quantity, price}, position, 1'000, l);
}
Verdict sell(std::int64_t quantity, std::int64_t price, std::int64_t position = 0, Limits l = limits) {
    return check_order({false, quantity, price}, position, 1'000, l);
}
}  // namespace

TEST_CASE("a normal order passes") {
    CHECK((buy(50, 1'000) == Verdict::ok));
    CHECK((sell(50, 1'000) == Verdict::ok));
}

TEST_CASE("the quantity goes from 1 to the maximum") {
    CHECK((buy(0, 1'000) == Verdict::bad_quantity));
    CHECK((buy(-5, 1'000) == Verdict::bad_quantity));
    CHECK((buy(1, 1'000) == Verdict::ok));
    CHECK((buy(100, 1'000) == Verdict::ok));
    CHECK((buy(101, 1'000) == Verdict::bad_quantity));
}

TEST_CASE("the price may be 10 percent away, up and down") {
    CHECK((buy(1, 1'100) == Verdict::ok));
    CHECK((buy(1, 1'101) == Verdict::price_too_far));
    CHECK((buy(1, 900) == Verdict::ok));
    CHECK((buy(1, 899) == Verdict::price_too_far));
}

TEST_CASE("the value of one order is limited") {
    Limits l = limits;
    l.max_value = 50'000;
    CHECK((buy(50, 1'000, 0, l) == Verdict::ok));
    CHECK((buy(51, 1'000, 0, l) == Verdict::too_much_value));
    // The price of the order counts, not the last one.
    CHECK((buy(50, 1'001, 0, l) == Verdict::too_much_value));
}

TEST_CASE("the position is limited in both directions") {
    CHECK((buy(100, 1'000, 400) == Verdict::ok));
    CHECK((buy(100, 1'000, 401) == Verdict::position_limit));
    CHECK((sell(100, 1'000, -400) == Verdict::ok));
    CHECK((sell(100, 1'000, -401) == Verdict::position_limit));
}

// The limit can be lowered while we already own more. Then we must be able to get out.
TEST_CASE("an order that makes the position smaller always passes") {
    CHECK((sell(100, 1'000, 900) == Verdict::ok));
    CHECK((buy(100, 1'000, -900) == Verdict::ok));
}

TEST_CASE("the first problem is the one that is reported") {
    Limits l = limits;
    l.max_value = 10;
    CHECK((buy(101, 5'000, 500, l) == Verdict::bad_quantity));
    CHECK((buy(100, 5'000, 500, l) == Verdict::price_too_far));
    CHECK((buy(100, 1'000, 500, l) == Verdict::too_much_value));
}
