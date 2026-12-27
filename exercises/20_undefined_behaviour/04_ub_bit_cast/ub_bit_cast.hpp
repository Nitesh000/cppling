// ub_bit_cast: Looking at the bits
//
// Files, networks and some clever tricks need the raw bytes of a value. In C,
// people wrote *(unsigned*)&f. In C++ that is undefined behaviour, twice:
//
// - Strict aliasing: the compiler assumes that a float* and an unsigned* never
//   point to the same memory, and reorders reads and writes accordingly.
// - Alignment: an int must begin at an address divisible by 4. Some processors
//   refuse to read it anywhere else.
//
// The legal ways: std::bit_cast copies the bits into another type of the same
// size, std::memcpy copies bytes from anywhere, and shifting builds a number
// from single bytes, whatever the byte order of your computer is.
//
//     auto pattern = std::bit_cast<std::uint64_t>(3.14);
//
// YOUR TASK: remove every reinterpret_cast. The first three functions must work
// at compile time too, where the compiler refuses to look away.
//
// Check it:  ./cppling check ub_bit_cast
// Stuck?     ./cppling hint ub_bit_cast
#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>

// The 32 bits of a float.
constexpr std::uint32_t bits_of(float f) { return *reinterpret_cast<const std::uint32_t*>(&f); }

// True if the sign bit (the highest one) is set. -0.0f has it as well.
constexpr bool has_minus_sign(float f) { return *reinterpret_cast<const std::int32_t*>(&f) < 0; }

// The famous trick from the game Quake III: roughly 1 / sqrt(x), without a
// division or a root.
constexpr float fast_inverse_sqrt(float x) {
    std::uint32_t i = 0x5f3759df - (*reinterpret_cast<std::uint32_t*>(&x) >> 1);
    float y = *reinterpret_cast<float*>(&i);
    return y * (1.5f - 0.5f * x * y * y);
}

// Four bytes from a network packet, the most significant byte first. The
// caller guarantees offset + 4 <= packet.size().
inline std::uint32_t read_u32_big_endian(std::span<const std::byte> packet, std::size_t offset) {
    std::uint32_t raw = *reinterpret_cast<const std::uint32_t*>(packet.data() + offset);
    return std::byteswap(raw);
}
