#include "sfinae_to_concepts.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {
struct NonConstSize {
    int size() { return 1; }
};

template <typename T>
constexpr bool half_accepts = requires(T x) { half(x); };
template <typename T>
constexpr bool show_accepts = requires(T x) { show(x); };
template <typename T>
constexpr bool length_accepts = requires(const T& x) { length(x); };

// With an additional parameter, one of these calls compiles.
template <typename T>
constexpr bool half_has_extra = requires(T x) { half<T, void>(x); } || requires(T x) { half<T, 0>(x); };
template <typename T>
constexpr bool show_has_extra = requires(T x) { show<T, void>(x); } || requires(T x) { show<T, 0>(x); };
template <typename T>
constexpr bool length_has_extra = requires(const T& x) { length<T, void>(x); } || requires(const T& x) { length<T, 0>(x); };
}  // namespace

TEST_CASE("the results are the same as before") {
    CHECK(half(9) == 4);
    CHECK(half(9.0) == 4.5);
    CHECK(show(5) == "whole 5");
    CHECK(show(5000000000L) == "whole 5000000000");
    CHECK(show(2.5) == "number 2.500000");
    CHECK(show(true) == "whole 1");
    CHECK(length(std::vector<int>{1, 2, 3}) == std::size_t{3});
    CHECK(length(std::string("four")) == std::size_t{4});
}

TEST_CASE("the same types are accepted") {
    CHECK(half_accepts<int>);
    CHECK(half_accepts<float>);
    CHECK(show_accepts<char>);
    CHECK(show_accepts<long double>);
    CHECK(length_accepts<std::string>);
}

TEST_CASE("the same types are refused") {
    CHECK_FALSE(half_accepts<std::string>);
    CHECK_FALSE(half_accepts<int*>);
    CHECK_FALSE(show_accepts<std::string>);
    CHECK_FALSE(show_accepts<const char*>);
    CHECK_FALSE(length_accepts<int>);
    CHECK_MESSAGE(!length_accepts<NonConstSize>, "size() must work on a const object");
}

TEST_CASE("nobody can switch off the checks") {
    CHECK_MESSAGE(!half_has_extra<std::string>, "half<std::string, void>(text) gets past the check of the type");
}

TEST_CASE("the conditions don't hide in additional template parameters") {
    CHECK_MESSAGE(!half_has_extra<int>, "half still has a second template parameter");
    CHECK_MESSAGE(!show_has_extra<int>, "show for whole numbers still has a second template parameter");
    CHECK_MESSAGE(!show_has_extra<double>, "show for other numbers still has a second template parameter");
    CHECK_MESSAGE(!length_has_extra<std::string>, "length still has a second template parameter");
}
