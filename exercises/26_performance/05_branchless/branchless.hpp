// branchless: Don't make the CPU guess
//
// A CPU works on many instructions at the same time, like a production line. At an `if` it doesn't know yet which way
// the program goes, so it GUESSES, and works ahead. A right guess costs nothing. After a wrong one, it throws the work
// away and starts again: about 15 to 20 cycles lost, enough time for dozens of additions.
//
// CPUs guess amazingly well when there is a pattern. With random data there is none, and half of the guesses are wrong.
// That's why this loop is several times faster on sorted data:
//
//     for (int x : data)
//         if (x < 100) ++n;
//
// The way out: compute with the result of the comparison instead of branching on it. A bool converts to 0 or 1. For
// example, a price that is 5 lower for members, without an if:
//
//     price -= 5 * static_cast<int>(is_member);
//
// YOUR TASK: rewrite the three functions, so that no branch depends on the values. Loops over the length are fine: they
// are easy to guess. The tests call your templates with the type from probe.hpp, which counts every decision (`if`,
// `?:`, `&&`, `while`) made on a comparison of two values.
//   - count_below: how many values are less than limit.
//   - keep_below: copies those values to `out`, in the same order, and returns how many there are. `out` is as long as
//     `in`, and what you write behind the result doesn't matter.
//   - find_place: `sorted` is ascending. Returns the position of the first value that is not less than `value`, or
//     sorted.size(). It must still be a binary search, with at most about log2(n) + 2 comparisons.
//
// Check it:  ./cppling check branchless
// Stuck?     ./cppling hint branchless

#pragma once

#include <cstddef>
#include <span>

template <class T>
std::size_t count_below(std::span<const T> values, T limit) {
    std::size_t n = 0;
    for (const T& v : values)
        if (v < limit) ++n;
    return n;
}

template <class T>
std::size_t keep_below(std::span<const T> in, std::span<T> out, T limit) {
    std::size_t n = 0;
    for (const T& v : in)
        if (v < limit) out[n++] = v;
    return n;
}

template <class T>
std::size_t find_place(std::span<const T> sorted, T value) {
    std::size_t first = 0;
    std::size_t last = sorted.size();
    while (first < last) {
        const std::size_t middle = first + (last - first) / 2;
        if (sorted[middle] < value)
            first = middle + 1;
        else
            last = middle;
    }
    return first;
}
