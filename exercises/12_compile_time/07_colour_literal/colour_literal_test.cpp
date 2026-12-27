#include "colour_literal.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace {

template <auto F>
constexpr bool at_compile_time = requires { typename std::bool_constant<(F(), true)>; };

std::string show(Colour c) {
    return std::to_string(c.red) + " " + std::to_string(c.green) + " " + std::to_string(c.blue);
}

}  // namespace

TEST_CASE("long colours are read") {
    CHECK(show(parse_colour("#ff8800")) == "255 136 0");
    CHECK(show(parse_colour("#000001")) == "0 0 1");
    CHECK(show(parse_colour("#1A2b3C")) == "26 43 60");
    CHECK(show(parse_colour("#90afAF")) == "144 175 175");
}

TEST_CASE("in short colours every digit counts twice") {
    CHECK(show(parse_colour("#f80")) == "255 136 0");
    CHECK(show(parse_colour("#123")) == "17 34 51");
}

TEST_CASE("bad colours are refused at run time") {
    for (std::string text : {"", "#", "ff8800", "#ff880", "#ff88000", "#ff88", "#gg0000", "#ff 800", "#-12", "ff88001"}) {
        CAPTURE(text);
        CHECK_THROWS_AS(parse_colour(text), std::invalid_argument);
    }
}

TEST_CASE("the literal is a colour") {
    CHECK(show("#ff8800"_rgb) == "255 136 0");
    CHECK(show("#fff"_rgb) == "255 255 255");
}

TEST_CASE("mix finds the middle") {
    CHECK(show(mix({0, 100, 255}, {10, 101, 255})) == "5 100 255");
}

TEST_CASE("the compiler can do all of it") {
    constexpr bool parse = at_compile_time<[] { return parse_colour("#ff8800"); }>;
    constexpr bool literal = at_compile_time<[] { return "#ff8800"_rgb; }>;
    constexpr bool mixing = at_compile_time<[] { return mix({1, 2, 3}, {4, 5, 6}); }>;
    CHECK_MESSAGE(parse, "parse_colour can't run at compile time");
    CHECK_MESSAGE(literal, "the literal can't be used at compile time");
    CHECK_MESSAGE(mixing, "mix can't run at compile time");
}

TEST_CASE("bad colours are refused at compile time") {
    constexpr bool five_digits = at_compile_time<[] { return parse_colour("#ff880"); }>;
    constexpr bool strange_digit = at_compile_time<[] { return parse_colour("#gg0000"); }>;
    CHECK_FALSE(five_digits);
    CHECK_FALSE(strange_digit);
}
