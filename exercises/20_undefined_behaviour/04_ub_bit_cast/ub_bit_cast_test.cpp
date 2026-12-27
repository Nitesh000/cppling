#include "ub_bit_cast.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <cstdint>

// The compiler calculates these. With undefined behaviour it says no.
constexpr std::uint32_t one = bits_of(1.0f);
constexpr bool minus_zero = has_minus_sign(-0.0f);
constexpr float half = fast_inverse_sqrt(4.0f);

TEST_CASE("the bits of a float") {
    CHECK(one == 0x3f800000u);
    CHECK(bits_of(0.0f) == 0u);
    CHECK(bits_of(-2.0f) == 0xc0000000u);
}

TEST_CASE("the sign, even of zero") {
    CHECK(minus_zero);
    CHECK_FALSE(has_minus_sign(0.0f));
    CHECK(has_minus_sign(-1e-30f));
    CHECK_FALSE(has_minus_sign(1e30f));
}

TEST_CASE("the fast inverse square root is nearly right") {
    CHECK(half == doctest::Approx(0.5).epsilon(0.002));
    CHECK(fast_inverse_sqrt(100.0f) == doctest::Approx(0.1).epsilon(0.002));
    CHECK(fast_inverse_sqrt(0.25f) == doctest::Approx(2.0).epsilon(0.002));
}

TEST_CASE("numbers at any place in a packet") {
    alignas(8) std::array<std::byte, 8> packet{std::byte{0x12}, std::byte{0x34}, std::byte{0x56}, std::byte{0x78},
                                               std::byte{0x9a}, std::byte{0xbc}, std::byte{0xde}, std::byte{0xf0}};
    CHECK(read_u32_big_endian(packet, 0) == 0x12345678u);
    CHECK(read_u32_big_endian(packet, 1) == 0x3456789au);
    CHECK(read_u32_big_endian(packet, 3) == 0x789abcdeu);
    CHECK(read_u32_big_endian(packet, 4) == 0x9abcdef0u);
}
