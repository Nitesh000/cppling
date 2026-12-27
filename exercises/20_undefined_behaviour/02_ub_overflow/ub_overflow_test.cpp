#include "ub_overflow.hpp"

#include <doctest/doctest.h>

#include <climits>
#include <cstdint>
#include <optional>

TEST_CASE("sums that fit") {
    CHECK(checked_add(2, 3) == 5);
    CHECK(checked_add(INT_MAX, INT_MIN) == -1);
    CHECK(checked_add(INT_MAX - 1, 1) == INT_MAX);
    CHECK(checked_add(INT_MIN + 1, -1) == INT_MIN);
    CHECK(checked_add(INT_MIN, 0) == INT_MIN);
}

TEST_CASE("sums that don't fit") {
    CHECK(checked_add(INT_MAX, 1) == std::nullopt);
    CHECK(checked_add(1, INT_MAX) == std::nullopt);
    CHECK(checked_add(INT_MIN, -1) == std::nullopt);
    CHECK(checked_add(INT_MIN, INT_MIN) == std::nullopt);
}

TEST_CASE("the middle of two positions") {
    CHECK(middle(0, 10) == 5);
    CHECK(middle(3, 4) == 3);
    CHECK(middle(7, 7) == 7);
    CHECK(middle(INT_MAX - 2, INT_MAX) == INT_MAX - 1);
    CHECK(middle(1'500'000'000, 2'000'000'000) == 1'750'000'000);
}

TEST_CASE("the distance from zero, for every int") {
    CHECK(magnitude(5) == 5u);
    CHECK(magnitude(-5) == 5u);
    CHECK(magnitude(0) == 0u);
    CHECK(magnitude(INT_MAX) == 2147483647u);
    CHECK(magnitude(INT_MIN) == 2147483648u);
}

TEST_CASE("each of the 64 bits") {
    std::uint64_t expected = 1;
    for (int bit = 0; bit < 64; ++bit) {
        CAPTURE(bit);
        CHECK(only_bit(bit) == expected);
        expected *= 2;
    }
}

TEST_CASE("the hash gives the published values") {
    CHECK(fnv1a("") == 0x811c9dc5u);
    CHECK(fnv1a("a") == 0xe40c292cu);
    CHECK(fnv1a("foobar") == 0xbf9cf968u);
}

TEST_CASE("the hash doesn't depend on whether char has a sign") {
    // 2166136261 ^ 0xC3, times the prime, modulo 2^32
    std::uint64_t expected = ((2166136261ull ^ 0xC3u) * 16777619ull) & 0xFFFFFFFFull;
    CHECK(fnv1a("\xC3") == expected);
}
