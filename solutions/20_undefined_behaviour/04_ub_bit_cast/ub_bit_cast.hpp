// ub_bit_cast: solution
#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>

// bit_cast checks at compile time that both types have the same size and may be
// copied bytewise. With optimisation it costs nothing: one register move.
constexpr std::uint32_t bits_of(float f) { return std::bit_cast<std::uint32_t>(f); }

// `f < 0` would be wrong for -0.0f. In real code: std::signbit from <cmath>.
constexpr bool has_minus_sign(float f) { return (bits_of(f) >> 31) != 0; }

// A nice piece of history. On today's processors the normal 1 / std::sqrt(x)
// is usually faster and exact, so measure before you become this clever.
constexpr float fast_inverse_sqrt(float x) {
    float y = std::bit_cast<float>(0x5f3759df - (bits_of(x) >> 1));
    return y * (1.5f - 0.5f * x * y * y);
}

// No alignment problem, because we only read single bytes, and correct on
// big-endian machines too, because it says what we mean. Compilers recognise
// the pattern and turn it into one load and one byte swap.
// The alternative: std::memcpy into a uint32_t, then byteswap if
// std::endian::native is little.
inline std::uint32_t read_u32_big_endian(std::span<const std::byte> packet, std::size_t offset) {
    std::uint32_t value = 0;
    for (std::size_t i = 0; i < 4; ++i) value = value << 8 | std::to_integer<std::uint32_t>(packet[offset + i]);
    return value;
}
