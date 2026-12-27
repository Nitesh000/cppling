#include "string_tools.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {

// Shows every piece in quotes: ["a", "", "b"]
std::string show(const std::vector<std::string>& pieces) {
    std::string text = "[";
    for (const std::string& piece : pieces) {
        if (text.size() > 1) text += ", ";
        text += '"' + piece + '"';
    }
    return text + "]";
}

}  // namespace

TEST_CASE("trim removes spaces at both ends") {
    CHECK(trim("  hello") == "hello");
    CHECK(trim("hello   ") == "hello");
    CHECK(trim("   hello ") == "hello");
}

TEST_CASE("trim keeps spaces in the middle") {
    CHECK(trim(" hello big  world ") == "hello big  world");
}

TEST_CASE("trim leaves tidy text alone") {
    CHECK(trim("x") == "x");
    CHECK(trim("hello") == "hello");
}

TEST_CASE("trim copes with empty text and with nothing but spaces") {
    CHECK(trim("") == "");
    CHECK(trim("    ") == "");
}

TEST_CASE("split cuts at every separator") {
    CHECK(show(split("red,green,blue", ',')) == R"(["red", "green", "blue"])");
    CHECK(show(split("12:30", ':')) == R"(["12", "30"])");
}

TEST_CASE("text without a separator is one piece") {
    CHECK(show(split("alone", ',')) == R"(["alone"])");
    CHECK(show(split("", ',')) == R"([""])");
}

TEST_CASE("split keeps empty pieces") {
    CHECK(show(split("a,b,,c", ',')) == R"(["a", "b", "", "c"])");
    CHECK(show(split(",a,", ',')) == R"(["", "a", ""])");
}

TEST_CASE("join puts the glue only between pieces") {
    CHECK(join({"a", "b", "c"}, " + ") == "a + b + c");
    CHECK(join({"alone"}, ", ") == "alone");
    CHECK(join({}, ", ") == "");
}

TEST_CASE("join does not lose empty pieces") {
    CHECK(join({"", "a", ""}, ",") == ",a,");
}

TEST_CASE("join undoes split") {
    const std::string text = "usr/local//bin/";
    CHECK(join(split(text, '/'), "/") == text);
}
