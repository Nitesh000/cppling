// ub_overflow: solution
#pragma once

#include <climits>
#include <cstdint>
#include <optional>
#include <string_view>

// Ask first, then add. The subtractions can't overflow, because of the signs.
// Professionals often use the compiler's builtin instead, it is one machine
// instruction: `if (__builtin_add_overflow(a, b, &sum)) return std::nullopt;`
inline std::optional<int> checked_add(int a, int b) {
    if (b > 0 && a > INT_MAX - b) return std::nullopt;
    if (b < 0 && a < INT_MIN - b) return std::nullopt;
    return a + b;
}

// This bug sat in the binary search of Java's library for nine years. It needs
// more than a billion elements to show. std::midpoint (C++20, <numeric>) does
// the right thing too, even for negative numbers.
inline int middle(int low, int high) { return low + (high - low) / 2; }

// -INT_MIN doesn't exist as an int. Unsigned numbers wrap, so subtracting there
// is defined, and gives exactly the number we want.
inline unsigned magnitude(int x) { return x < 0 ? 0u - static_cast<unsigned>(x) : static_cast<unsigned>(x); }

// The cast came too late: `1 << bit` was calculated as an int. The type of the
// LEFT side decides how many bits there are.
inline std::uint64_t only_bit(int bit) { return std::uint64_t{1} << bit; }

// Hashes, checksums and random numbers belong into unsigned types. The cast to
// unsigned char matters: a char is signed on x86 and unsigned on ARM, so the
// same text would have had two hashes.
inline std::uint32_t fnv1a(std::string_view text) {
    std::uint32_t hash = 2166136261u;
    for (char c : text) {
        hash ^= static_cast<unsigned char>(c);
        hash *= 16777619u;
    }
    return hash;
}
