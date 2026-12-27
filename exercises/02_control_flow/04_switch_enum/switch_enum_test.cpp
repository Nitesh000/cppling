#include "switch_enum.hpp"

#include <doctest/doctest.h>

#include <string>

TEST_CASE("every light tells the driver what to do") {
    CHECK(action(Light::red) == "stop");
    CHECK(action(Light::green) == "go");
    CHECK(action(Light::yellow) == "slow down");
    CHECK(action(Light::flashing) == "look around");
}

TEST_CASE("every light has its time") {
    CHECK(seconds(Light::red) == 30);
    CHECK(seconds(Light::green) == 30);
    CHECK(seconds(Light::yellow) == 3);
    CHECK(seconds(Light::flashing) == 1);
}

TEST_CASE("red, green, yellow and red again") {
    CHECK_MESSAGE(next(Light::red) == Light::green, "after red comes green");
    CHECK_MESSAGE(next(Light::green) == Light::yellow, "after green comes yellow");
    CHECK_MESSAGE(next(Light::yellow) == Light::red, "after yellow comes red");
}

TEST_CASE("a flashing light keeps flashing") {
    CHECK_MESSAGE(next(Light::flashing) == Light::flashing, "after flashing comes flashing");
}
