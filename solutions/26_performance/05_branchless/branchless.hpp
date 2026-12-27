// branchless: solution

#pragma once

#include <cstddef>
#include <span>

template <class T>
std::size_t count_below(std::span<const T> values, T limit) {
    std::size_t n = 0;
    // With -O2, compilers often find this version on their own for such a simple loop, and then also use SIMD.
    for (const T& v : values) n += static_cast<std::size_t>(v < limit);
    return n;
}

template <class T>
std::size_t keep_below(std::span<const T> in, std::span<T> out, T limit) {
    std::size_t n = 0;
    for (const T& v : in) {
        // Always write, but only sometimes move on. A value we don't want is overwritten by the next one. This does more
        // work than the version with `if`, and is still faster on random data, because a wrong guess costs more than a
        // few extra writes. Compilers can't do this step for you: they may not invent writes to memory.
        out[n] = v;
        n += static_cast<std::size_t>(v < limit);
    }
    return n;
}

template <class T>
std::size_t find_place(std::span<const T> sorted, T value) {
    std::size_t first = 0;
    std::size_t length = sorted.size();
    // The answer is always in [first, first + length]. The number of rounds depends only on the size of the array, so
    // the CPU can predict the end of this loop.
    while (length > 1) {
        const std::size_t half = length / 2;
        first += half * static_cast<std::size_t>(sorted[first + half - 1] < value);
        length -= half;
    }
    if (length == 1) first += static_cast<std::size_t>(sorted[first] < value);
    return first;
}

// When is this worth it? Only in hot loops, with data that can't be predicted. If an `if` goes the same way 99 % of the
// time, keep it: the CPU guesses right and even skips the work. `perf stat -e branch-misses` shows the wrong guesses.
