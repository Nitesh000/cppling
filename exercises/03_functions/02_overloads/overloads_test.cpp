#include "overloads.hpp"

#include <doctest/doctest.h>

#include <string>

TEST_CASE("whole numbers") {
    CHECK(describe(7) == "the number 7");
    CHECK(describe(-3) == "the number -3");
}

TEST_CASE("numbers with a fraction get two digits") {
    CHECK(describe(2.5) == "the number 2.50");
    CHECK(describe(3.0) == "the number 3.00");
    CHECK(describe(0.126) == "the number 0.13");
}

TEST_CASE("true and false become yes and no") {
    CHECK(describe(true) == "yes");
    CHECK(describe(false) == "no");
    CHECK_MESSAGE(describe(3 > 5) == "no", "a comparison is a bool too");
}

TEST_CASE("a std::string is described as text") {
    const std::string name{"Mia"};
    CHECK(describe(name) == "the text 'Mia' with 3 characters");
    CHECK(describe(std::string{}) == "the text '' with 0 characters");
}

TEST_CASE("text in quotes is described as text too, not as something else") {
    CHECK(describe("hi") == "the text 'hi' with 2 characters");
    CHECK(describe("") == "the text '' with 0 characters");
}
