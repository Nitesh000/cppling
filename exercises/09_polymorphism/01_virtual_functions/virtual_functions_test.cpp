#include "virtual_functions.hpp"

#include <doctest/doctest.h>

#include <string>

TEST_CASE("each instrument plays its own sound in a solo") {
    CHECK_MESSAGE(solo(Violin{}) == "fiddle fiddle", "solo sees an Instrument&, but the real object is a Violin");
    CHECK(solo(Drum{}) == "boom boom");
}

TEST_CASE("an ordinary instrument still makes its quiet sound") {
    CHECK(solo(Instrument{}) == "... ...");
}

TEST_CASE("a concert mixes them") {
    Violin v;
    Drum d;
    CHECK(concert({&v, &d, &v}, 0) == "fiddle boom fiddle");
    CHECK(concert({}, 0) == "");
}

TEST_CASE("the loudness comes from the real object too") {
    Violin v;
    Drum d;
    CHECK_MESSAGE(concert({&v, &d}, 3) == "boom", "a Drum has loudness 5, a Violin keeps the 1 of every Instrument");
}

TEST_CASE("new kinds of instruments just work") {
    struct Triangle : Instrument {
        std::string sound() const { return "ting"; }
    };
    CHECK_MESSAGE(solo(Triangle{}) == "ting ting", "solo should work with instruments it has never heard of");
}
