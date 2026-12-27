#include "type_traits.hpp"

#include <doctest/doctest.h>

#include <string>
#include <type_traits>  // to check yours against the original

namespace {
template <typename Got, typename Expected>
void check_type(const std::string& question) {
    constexpr bool same = std::is_same_v<Got, Expected>;
    CHECK_MESSAGE(same, question << " is a different type");
}
struct Big {
    char data[100];
};
struct AlsoBig {
    char data[100];
};
}  // namespace

TEST_CASE("Same compares types") {
    CHECK(Same<int, int>::value);
    CHECK(Same<const char*, const char*>::value);
    CHECK_FALSE(Same<int, long>::value);
    CHECK_FALSE(Same<int, const int>::value);
    CHECK_FALSE(Same<int, int&>::value);
}

TEST_CASE("RemoveConst removes the outer const") {
    check_type<RemoveConst<const int>::type, int>("const int -> int");
    check_type<RemoveConst<int>::type, int>("int -> int");
    check_type<RemoveConst<int* const>::type, int*>("int* const -> int*");
    check_type<RemoveConst<const int*>::type, const int*>("const int* -> const int* (the pointer itself isn't const)");
}

TEST_CASE("RemoveReference removes both kinds of references") {
    check_type<RemoveReference<int&>::type, int>("int& -> int");
    check_type<RemoveReference<int&&>::type, int>("int&& -> int");
    check_type<RemoveReference<const int&>::type, const int>("const int& -> const int");
    check_type<RemoveReference<int>::type, int>("int -> int");
}

TEST_CASE("Bare removes the reference and the const") {
    check_type<Bare<const int&>::type, int>("const int& -> int");
    check_type<Bare<const std::string&&>::type, std::string>("const std::string&& -> std::string");
    check_type<Bare<const int>::type, int>("const int -> int");
    check_type<Bare<int*>::type, int*>("int* -> int*");
}

TEST_CASE("ArrayLength finds the length of an array type") {
    CHECK(ArrayLength<int[5]>::value == std::size_t{5});
    CHECK(ArrayLength<const char[1]>::value == std::size_t{1});
    CHECK(ArrayLength<int[3][7]>::value == std::size_t{3});
    CHECK(ArrayLength<int>::value == std::size_t{0});
    CHECK(ArrayLength<int*>::value == std::size_t{0});
}

TEST_CASE("IsAnyOf searches a list of types") {
    CHECK(IsAnyOf<int, int, char>::value);
    CHECK(IsAnyOf<char, int, long, char>::value);
    CHECK_FALSE(IsAnyOf<short, int, long, char>::value);
    CHECK_FALSE(IsAnyOf<int>::value);
}

TEST_CASE("LargestType compares sizes") {
    check_type<LargestType<char>::type, char>("the largest of char");
    check_type<LargestType<char, double, short>::type, double>("the largest of char, double, short");
    check_type<LargestType<char, short, Big>::type, Big>("the largest of char, short, Big");
    check_type<LargestType<Big, char>::type, Big>("the largest of Big, char");
    check_type<LargestType<char, Big, AlsoBig, int>::type, Big>("the first of two equally large types");
}
