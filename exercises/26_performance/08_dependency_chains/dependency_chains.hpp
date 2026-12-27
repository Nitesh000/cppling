// dependency_chains: Adding eight numbers at once
//
// A modern CPU core can start two or more floating point additions in every cycle, but each takes about 4 cycles until
// its result is ready. Now look at a simple sum:
//
//     sum = sum + a[0];   sum = sum + a[1];   sum = sum + a[2];  ...
//
// Each addition needs the result of the one before. It is one long CHAIN, and the CPU spends most of its time waiting.
//
//     one chain:      a0 -> a1 -> a2 -> a3 -> a4 -> a5 -> a6 -> a7        8 steps
//     two chains:     a0 -> a2 -> a4 -> a6 \.
//                     a1 -> a3 -> a5 -> a7 -> together                    5 steps
//
// With 8 independent sums ("lanes"), the CPU works on all of them at the same time. Even better: the compiler sees that
// 8 equal operations stand side by side, and uses SIMD instructions, which add 4, 8 or 16 numbers at once.
//
// Why doesn't the compiler do this on its own? Because floating point numbers are rounded, (a + b) + c and a + (b + c)
// can differ in the last digit. The compiler must not change your results. You may decide that it doesn't matter.
//
// YOUR TASK: rewrite sum and dot, so that the longest chain gets at least 7 times shorter for 1024 numbers. The type
// Traced in traced.hpp measures it. All lengths must work, not only multiples of 8, and don't do more than a few extra
// operations.
//
// Check it:  ./cppling check dependency_chains
// Stuck?     ./cppling hint dependency_chains

#pragma once

#include <cstddef>
#include <span>

// The sum of all values.
template <class T>
T sum(std::span<const T> a) {
    T total{};
    for (std::size_t i = 0; i < a.size(); ++i) total += a[i];
    return total;
}

// a[0] * b[0] + a[1] * b[1] + ...   Both have the same length.
template <class T>
T dot(std::span<const T> a, std::span<const T> b) {
    T total{};
    for (std::size_t i = 0; i < a.size(); ++i) total += a[i] * b[i];
    return total;
}
