#include <doctest/doctest.h>

#include "temperature.hpp"
#include "weather.hpp"

TEST_CASE("Celsius to Fahrenheit") {
    CHECK(to_fahrenheit(0) == doctest::Approx(32));
    CHECK(to_fahrenheit(100) == doctest::Approx(212));
    CHECK(to_fahrenheit(36.6) == doctest::Approx(97.88));
}

TEST_CASE("Fahrenheit to Celsius") {
    CHECK(to_celsius(32) == doctest::Approx(0));
    CHECK(to_celsius(212) == doctest::Approx(100));
    CHECK_MESSAGE(to_celsius(97.88) == doctest::Approx(36.6), "the fraction of the temperature must not get lost");
}

TEST_CASE("water freezes at 0 degrees Celsius") {
    CHECK(is_freezing(-3));
    CHECK(is_freezing(0));
    CHECK_FALSE(is_freezing(0.5));
}

TEST_CASE("the weather uses the library too") {
    CHECK(forecast(-3) == "-3 C, icy");
    CHECK(forecast(20) == "20 C, fine");
}
