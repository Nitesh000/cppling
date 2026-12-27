#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <stdexcept>

#include "roman.hpp"

TEST_CASE("small numbers") {
    CHECK(to_roman(1) == "I");
    CHECK(to_roman(4) == "IV");
    CHECK(to_roman(14) == "XIV");
}

TEST_CASE("large numbers") { CHECK(to_roman(3999) == "MMMCMXCIX"); }

TEST_CASE("numbers the Romans couldn't write") { CHECK_THROWS_AS(to_roman(0), std::out_of_range); }
