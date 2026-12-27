#include "strategy_shipping.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <vector>

TEST_CASE("a flat rate ignores the parcel") {
    auto p = flat_rate(490);
    CHECK(p({.grams = 10, .goods_value = 0}) == 490);
    CHECK(p({.grams = 90'000, .goods_value = 100'000}) == 490);
}

TEST_CASE("per kilo counts every kilo that was started") {
    auto p = per_kilo(200);
    struct Row { int grams; long price; };
    for (auto [grams, price] : {Row{1, 200}, Row{999, 200}, Row{1000, 200}, Row{1001, 400}, Row{2100, 600}, Row{5000, 1000}}) {
        CAPTURE(grams);
        CHECK(p({.grams = grams, .goods_value = 0}) == price);
    }
}

TEST_CASE("free_from asks the other strategy only below the limit") {
    int asked = 0;
    auto p = free_from(5000, [&](const Parcel&) { ++asked; return 700L; });
    CHECK(p({.grams = 1, .goods_value = 4999}) == 700);
    CHECK(asked == 1);
    CHECK_MESSAGE(p({.grams = 1, .goods_value = 5000}) == 0, "exactly the limit is free as well");
    CHECK(p({.grams = 1, .goods_value = 9000}) == 0);
    CHECK_MESSAGE(asked == 1, "when shipping is free, nobody needs the other price");
}

TEST_CASE("cheapest_of picks the lowest price for this parcel") {
    auto p = cheapest_of({flat_rate(900), per_kilo(200)});
    CHECK(p({.grams = 1500, .goods_value = 0}) == 400);
    CHECK(p({.grams = 8000, .goods_value = 0}) == 900);
    CHECK(cheapest_of({flat_rate(5)})({.grams = 1, .goods_value = 0}) == 5);
}

TEST_CASE("strategies can be nested as deep as you like") {
    auto p = free_from(10'000, cheapest_of({flat_rate(900), free_from(2'000, per_kilo(300))}));
    CHECK(p({.grams = 1500, .goods_value = 100}) == 600);
    CHECK(p({.grams = 1500, .goods_value = 2'000}) == 0);
    CHECK(p({.grams = 9500, .goods_value = 100}) == 900);
}

TEST_CASE("the checkout adds the shipping and can change its strategy") {
    Checkout c(flat_rate(500));
    const Parcel p{.grams = 2500, .goods_value = 3000};
    CHECK(c.total(p) == 3500);
    c.change_pricing(per_kilo(100));
    CHECK(c.total(p) == 3300);
}

TEST_CASE("a missing strategy is refused at once") {
    CHECK_THROWS_AS(Checkout(Pricing{}), std::invalid_argument);
    Checkout c(flat_rate(500));
    CHECK_THROWS_AS(c.change_pricing(nullptr), std::invalid_argument);
    CHECK_MESSAGE(c.total({.grams = 1, .goods_value = 1000}) == 1500, "after a refused change the old strategy still works");
    CHECK_THROWS_AS(free_from(100, Pricing{}), std::invalid_argument);
    CHECK_THROWS_AS(cheapest_of({}), std::invalid_argument);
    CHECK_THROWS_AS(cheapest_of({flat_rate(1), Pricing{}}), std::invalid_argument);
}
