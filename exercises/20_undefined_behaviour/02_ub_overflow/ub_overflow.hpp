// ub_overflow: Numbers that are too big
//
// When a signed calculation leaves its range, that is undefined behaviour. So a
// check AFTERWARDS comes too late: the compiler may assume that it can't happen,
// and remove your check. Three ways out:
//
//     if (a > INT_MAX - 100) ...              // ask before you calculate
//     std::int64_t big = std::int64_t{a} * b; // calculate in a larger type
//     std::uint32_t h = ...;                  // wrapping around is wanted
//
// Mind small types: `short * short` is calculated as int, and 1 is an int too.
//
// YOUR TASK: these functions work for small numbers. Repair them, so that they
// are correct for ALL values, without undefined behaviour. The names, the
// parameters and the results' types stay as they are.
//
// Check it:  ./cppling check ub_overflow
// Stuck?     ./cppling hint ub_overflow
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

// The sum, or nothing if it doesn't fit into an int.
inline std::optional<int> checked_add(int a, int b) {
    int sum = a + b;
    if (b > 0 && sum < a) return std::nullopt;
    if (b < 0 && sum > a) return std::nullopt;
    return sum;
}

// The middle between two positions, as a binary search needs it. low <= high.
inline int middle(int low, int high) { return (low + high) / 2; }

// The distance of x from zero.
inline unsigned magnitude(int x) { return static_cast<unsigned>(x < 0 ? -x : x); }

// A number in which only this bit is 1. 0 <= bit <= 63.
inline std::uint64_t only_bit(int bit) { return static_cast<std::uint64_t>(1 << bit); }

// The well-known hash FNV-1a, with 32 bits. It is supposed to wrap around.
inline std::uint32_t fnv1a(std::string_view text) {
    int hash = static_cast<int>(2166136261u);
    for (char c : text) {
        hash ^= c;
        hash *= 16777619;
    }
    return static_cast<std::uint32_t>(hash);
}
