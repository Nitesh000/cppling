// unhappy_paths: solution

#include "volume.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>

TEST_CASE("percentages are read with and without the sign") {
    CHECK(parse_percent("50") == 50);
    CHECK(parse_percent("50%") == 50);
}

// Borders: the last value that is fine and the first one that is not. Tests
// with 50 and 1000 would never notice a > that became a >=.
TEST_CASE("0 and 100 are allowed, 101 is not") {
    CHECK(parse_percent("0") == 0);
    CHECK(parse_percent("100") == 100);
    CHECK_THROWS_AS(parse_percent("101"), std::out_of_range);
}

// A table of bad inputs is short, and adding the next strange one is easy.
TEST_CASE("text that is not a percentage is refused") {
    for (std::string text : {"", "%", "abc", "5x", "x5", "-5", "5%%", "5 %"}) {
        CAPTURE(text);  // tells us which one failed
        CHECK_THROWS_AS(parse_percent(text), std::invalid_argument);
    }
}

TEST_CASE("setting the volume changes the level and counts") {
    Volume v;
    CHECK(v.level() == 20);
    v.set("35%");
    CHECK(v.level() == 35);
    CHECK(v.changes() == 1);
}

// The part that is forgotten most often: the state after the exception.
TEST_CASE("a refused volume changes nothing") {
    Volume v;
    CHECK_THROWS_AS(v.set("200"), std::out_of_range);
    CHECK_THROWS_AS(v.set("loud"), std::invalid_argument);
    CHECK(v.level() == 20);
    CHECK(v.changes() == 0);
}
