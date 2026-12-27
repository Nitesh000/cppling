#include <doctest/doctest.h>

#include "rooms.hpp"
#include "temperature.hpp"

TEST_CASE("the conversions are correct") {
    CHECK(to_fahrenheit(100) == doctest::Approx(212));
    CHECK(to_celsius(212) == doctest::Approx(100));
    CHECK(oven_dial_in_fahrenheit(180) == doctest::Approx(356));
    CHECK(too_cold_for_tomatoes(41));
    CHECK_FALSE(too_cold_for_tomatoes(68));
}

TEST_CASE("all .cpp files share one counter") {
    CHECK_MESSAGE(counter_seen_by_kitchen() == &conversions, "kitchen.cpp has a counter of its own");
    CHECK_MESSAGE(counter_seen_by_greenhouse() == &conversions, "greenhouse.cpp has a counter of its own");

    int before = conversions;
    oven_dial_in_fahrenheit(200);
    too_cold_for_tomatoes(50);
    to_celsius(0);
    CHECK_MESSAGE(conversions == before + 3, "each of the three calls came from another .cpp file, and all must count");
}
