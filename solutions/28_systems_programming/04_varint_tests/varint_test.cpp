// varint_tests: solution

#include "varint.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <limits>
#include <string>

constexpr std::uint64_t max64 = std::numeric_limits<std::uint64_t>::max();

// Known bytes come from the specification, not from running the code. They pin
// down the format itself. (A round trip can't notice a swapped byte order.)
TEST_CASE("known numbers have known bytes") {
    CHECK(encode_varint(0) == std::string(1, '\0'));
    CHECK(encode_varint(5) == "\x05");
    CHECK(encode_varint(127) == "\x7f");
    CHECK(encode_varint(128) == "\x80\x01");
    CHECK(encode_varint(300) == "\xac\x02");
    CHECK(encode_varint(max64) == "\xff\xff\xff\xff\xff\xff\xff\xff\xff\x01");
}

// Bugs live at the borders, so visit each one: the last number that fits into
// n bytes, and the first that doesn't.
TEST_CASE("every border survives a round trip") {
    for (int bits = 0; bits < 64; ++bits) {
        const std::uint64_t power = std::uint64_t{1} << bits;
        for (std::uint64_t value : {power - 1, power, power + 1}) {
            CAPTURE(value);
            const auto bytes = encode_varint(value);
            const auto back = decode_varint(bytes);
            REQUIRE(back.has_value());
            CHECK(back->value == value);
            CHECK(back->length == bytes.size());
        }
    }
}

TEST_CASE("data after the number is left alone") {
    const auto result = decode_varint("\xac\x02\xff\xff");
    REQUIRE(result.has_value());
    CHECK(result->value == 300);
    CHECK(result->length == 2);
}

TEST_CASE("data that stops in the middle is refused") {
    CHECK_FALSE(decode_varint("").has_value());
    CHECK_FALSE(decode_varint("\x80").has_value());
    CHECK_FALSE(decode_varint("\xff\xff\xff").has_value());
}

TEST_CASE("numbers with more than 64 bits are refused") {
    CHECK(decode_varint("\xff\xff\xff\xff\xff\xff\xff\xff\xff\x01")->value == max64);
    CHECK_FALSE(decode_varint("\xff\xff\xff\xff\xff\xff\xff\xff\xff\x02").has_value());
    CHECK_FALSE(decode_varint(std::string(20, '\xff')).has_value());
}
