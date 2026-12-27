#include "function_templates.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <vector>

namespace {

// A type with < and nothing else: no >, no ==.
struct Version {
    int major_number;
    bool operator<(const Version& other) const { return major_number < other.major_number; }
};

// A type with == and nothing else.
struct Colour {
    int code;
    bool operator==(const Colour&) const = default;
};

// These helpers ask first whether a call compiles, so that you see a message
// instead of a page of compiler errors.
template <typename T, typename Test>
void check_largest(const std::string& type, const std::vector<T>& values, Test is_right) {
    if constexpr (requires { largest(values); })
        CHECK_MESSAGE(is_right(largest(values)), "largest returned the wrong " << type);
    else
        FAIL_CHECK("largest doesn't accept a std::vector<" << type << "> yet");
}

template <typename T, typename U>
void check_count(const std::string& call, const std::vector<T>& values, const U& wanted, int expected) {
    if constexpr (requires { count_equal(values, wanted); }) {
        CAPTURE(call);
        CHECK(count_equal(values, wanted) == expected);
    } else {
        FAIL_CHECK("count_equal doesn't accept this call: " << call);
    }
}

template <typename T>
constexpr bool largest_is_a_template = requires(std::vector<T> v) { largest<T>(v); };
template <typename T>
constexpr bool count_equal_is_a_template = requires(std::vector<T> v, T x) { count_equal<T>(v, x); };

}  // namespace

TEST_CASE("the old calls to largest still work") {
    CHECK(largest(std::vector<int>{3, 9, 2}) == 9);
    CHECK(largest(std::vector<int>{-3, -9, -2}) == -2);
    CHECK(largest(std::vector<double>{0.5, 0.25}) == 0.5);
    CHECK(largest(std::vector<std::string>{"pear", "zebra", "apple"}) == "zebra");
}

TEST_CASE("largest still refuses an empty list") {
    CHECK_THROWS_AS(largest(std::vector<int>{}), std::invalid_argument);
}

TEST_CASE("the old calls to count_equal still work") {
    CHECK(count_equal(std::vector<int>{1, 2, 1}, 1) == 2);
    std::vector<std::string> words = {"a", "b", "a", "a"};
    check_count("a vector of std::string and a literal such as \"a\"", words, "a", 3);
    CHECK(count_equal(words, std::string("x")) == 0);
}

TEST_CASE("largest works for types nobody thought of") {
    check_largest("long long", std::vector<long long>{1, 5'000'000'000}, [](long long x) { return x == 5'000'000'000; });
    check_largest("char", std::vector<char>{'a', 'x', 'c'}, [](char c) { return c == 'x'; });
}

TEST_CASE("largest only needs the operator <") {
    check_largest("Version", std::vector<Version>{{1}, {4}, {2}}, [](const Version& v) { return v.major_number == 4; });
}

TEST_CASE("count_equal works for types nobody thought of") {
    check_count("a vector of char and a char", std::vector<char>{'a', 'b', 'a'}, 'a', 2);
    check_count("a vector of Colour, which only has ==", std::vector<Colour>{{1}, {2}, {1}}, Colour{1}, 2);
}

TEST_CASE("both are templates now") {
    CHECK_MESSAGE(largest_is_a_template<int>, "largest<int>(...) should be possible");
    CHECK_MESSAGE(count_equal_is_a_template<int>, "count_equal<int>(...) should be possible");
}
