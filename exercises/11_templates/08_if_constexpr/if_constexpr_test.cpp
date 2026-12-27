#include "if_constexpr.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {
enum class Suit : std::uint8_t { hearts, spades };
}

TEST_CASE("numbers and enums need the size of their type") {
    CHECK(packed_size(std::int32_t{7}) == 4);
    CHECK(packed_size(2.5) == 8);
    CHECK(packed_size('x') == 1);
    CHECK(packed_size(true) == 1);
    CHECK(packed_size(Suit::spades) == 1);
}

TEST_CASE("strings need a length and their characters") {
    CHECK(packed_size(std::string("")) == 4);
    CHECK(packed_size(std::string("hello")) == 9);
}

TEST_CASE("lists need a length and all elements") {
    CHECK(packed_size(std::vector<std::int32_t>{}) == 4);
    CHECK(packed_size(std::vector<std::int32_t>{1, 2, 3}) == 16);
    CHECK(packed_size(std::vector<std::string>{"a", "bcd"}) == 4 + 5 + 7);
}

TEST_CASE("an optional needs one byte, and its value if it has one") {
    CHECK(packed_size(std::optional<std::int32_t>{}) == 1);
    CHECK(packed_size(std::optional<std::int32_t>{0}) == 5);
    CHECK(packed_size(std::optional<std::string>{"ab"}) == 1 + 6);
}

TEST_CASE("a pair needs the size of both parts") {
    CHECK(packed_size(std::pair<char, std::string>{'x', "abc"}) == 1 + 7);
}

TEST_CASE("types can be nested") {
    std::vector<std::pair<std::string, std::optional<double>>> prices = {{"tea", 1.5}, {"milk", std::nullopt}};
    CHECK(packed_size(prices) == 4 + (7 + 9) + (8 + 1));
    std::pair<std::pair<char, char>, std::optional<std::vector<char>>> deep = {{'a', 'b'}, std::vector<char>{'c'}};
    CHECK(packed_size(deep) == 2 + 1 + 5);
}
