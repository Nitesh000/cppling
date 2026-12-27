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
template <typename T>
T try_largest(const char* type, const std::vector<T>& values) {
    if constexpr (requires { largest(values); }) {
        return largest(values);
    } else {
        FAIL("largest doesn't accept a std::vector<" << type << "> yet");
        return values[0];
    }
}

template <typename T, typename U>
int try_count(const char* type, const std::vector<T>& values, const U& wanted) {
    if constexpr (requires { count_equal(values, wanted); }) {
        return count_equal(values, wanted);
    } else {
        FAIL("count_equal doesn't accept this call yet: " << type);
        return -1;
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
    CHECK(try_count("a vector of std::string and a literal such as \"a\"", words, "a") == 3);
    CHECK(count_equal(words, std::string("x")) == 0);
}

TEST_CASE("largest works for types nobody thought of") {
    CHECK(try_largest("long long", std::vector<long long>{1, 5'000'000'000}) == 5'000'000'000);
    CHECK(try_largest("char", std::vector<char>{'a', 'x', 'c'}) == 'x');
}

TEST_CASE("largest only needs the operator <") {
    CHECK(try_largest("Version", std::vector<Version>{{1}, {4}, {2}}).major_number == 4);
}

TEST_CASE("count_equal works for types nobody thought of") {
    CHECK(try_count("char", std::vector<char>{'a', 'b', 'a'}, 'a') == 2);
    CHECK(try_count("Colour, which only has ==", std::vector<Colour>{{1}, {2}, {1}}, Colour{1}) == 2);
}

TEST_CASE("both are templates now") {
    CHECK_MESSAGE(largest_is_a_template<int>, "largest<int>(...) should be possible");
    CHECK_MESSAGE(count_equal_is_a_template<int>, "count_equal<int>(...) should be possible");
}
