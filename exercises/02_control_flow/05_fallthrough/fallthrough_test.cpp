#include "fallthrough.hpp"

#include <doctest/doctest.h>

#include <string>

static void check_price(char button, int expected) {
    const std::string pressed(1, button);  // as text, so that a failure shows the letter
    CAPTURE(pressed);
    CHECK(price(button) == expected);
}

TEST_CASE("water costs 100 cents") {
    check_price('a', 100);
    check_price('A', 100);
}

TEST_CASE("juice costs 180 cents") {
    check_price('b', 180);
    check_price('B', 180);
}

TEST_CASE("coffee costs 220 cents") {
    check_price('c', 220);
    check_price('C', 220);
}

TEST_CASE("an unknown button costs nothing") {
    check_price('x', 0);
    check_price('1', 0);
}

TEST_CASE("each level includes the levels below it") {
    CHECK(benefits(1) == "newsletter");
    CHECK(benefits(2) == "10% off, newsletter");
    CHECK(benefits(3) == "free coffee, 10% off, newsletter");
}

TEST_CASE("an unknown level includes nothing") {
    CHECK(benefits(0) == "nothing");
    CHECK(benefits(4) == "nothing");
    CHECK(benefits(-1) == "nothing");
}
