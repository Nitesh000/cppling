#include "specialization.hpp"

#include <doctest/doctest.h>

#include <map>
#include <optional>
#include <string>
#include <vector>

struct Point {
    int x, y;
};

struct Secret {};

// A user of the library adds a type of their own.
template <>
struct JsonWriter<Point> {
    static std::string write(const Point& p) { return to_json(std::vector<int>{p.x, p.y}); }
};

TEST_CASE("numbers and truth values") {
    CHECK(to_json(42) == "42");
    CHECK(to_json(-1) == "-1");
    CHECK(to_json(true) == "true");
    CHECK(to_json(false) == "false");
}

TEST_CASE("strings are quoted, and special characters are escaped") {
    CHECK(to_json(std::string("hello")) == R"("hello")");
    CHECK(to_json(std::string("")) == R"("")");
    CHECK(to_json(std::string(R"(say "hi")")) == R"("say \"hi\"")");
    CHECK(to_json(std::string(R"(C:\temp)")) == R"("C:\\temp")");
}

TEST_CASE("lists") {
    CHECK(to_json(std::vector<int>{}) == "[]");
    CHECK(to_json(std::vector<int>{7}) == "[7]");
    CHECK(to_json(std::vector<int>{1, 2, 3}) == "[1,2,3]");
    CHECK(to_json(std::vector<std::string>{"a", "b"}) == R"(["a","b"])");
}

TEST_CASE("a list of truth values, which std::vector stores in a special way") {
    CHECK(to_json(std::vector<bool>{true, false}) == "[true,false]");
}

TEST_CASE("optional values") {
    CHECK(to_json(std::optional<int>{5}) == "5");
    CHECK(to_json(std::optional<int>{}) == "null");
    CHECK(to_json(std::optional<std::string>{"x"}) == R"("x")");
}

TEST_CASE("objects") {
    CHECK(to_json(std::map<std::string, int>{}) == "{}");
    CHECK(to_json(std::map<std::string, int>{{"b", 2}, {"a", 1}}) == R"({"a":1,"b":2})");
    CHECK_MESSAGE(to_json(std::map<std::string, bool>{{"a\"b", true}}) == R"({"a\"b":true})", "keys are strings too");
}

TEST_CASE("types can be nested as deeply as you like") {
    std::vector<std::map<std::string, std::vector<std::optional<int>>>> deep = {{{"a", {1, std::nullopt}}}, {}};
    CHECK(to_json(deep) == R"([{"a":[1,null]},{}])");
}

TEST_CASE("users can add their own types") {
    CHECK(to_json(std::vector<Point>{{1, 2}, {3, 4}}) == "[[1,2],[3,4]]");
    CHECK_MESSAGE(to_json(Secret{}) == "<unknown type>", "the general template should stay as it is");
}
