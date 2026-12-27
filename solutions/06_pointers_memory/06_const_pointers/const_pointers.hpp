// const_pointers: solution

#pragma once

#include <cstddef>

// From right to left: "a pointer to an int that is const". `int const*` is the
// same type, and some teams prefer it because the rule then has no exception.
using ReadOnly = const int*;

// "a const pointer to an int". This behaves much like a reference.
using Fixed = int* const;

// "a const pointer to an int that is const"
using Frozen = const int* const;

inline int count_zeros(const int* numbers, std::size_t size) {
    int count = 0;
    for (std::size_t i = 0; i < size; ++i) {
        // It said `= 0`, which overwrites the number and then compares the
        // result. With const data, the compiler refuses the assignment. That is
        // const at its best: it finds bugs before the program ever runs.
        if (numbers[i] == 0) ++count;
    }
    return count;
}

// The result must be const as well. Otherwise the function would turn read-only
// data into data that can be changed, and the compiler doesn't allow that.
inline const int* smallest(const int* numbers, std::size_t size) {
    // The pointer `best` itself moves, so it is a `const int*`, without a const
    // after the star.
    const int* best = numbers;
    for (std::size_t i = 1; i < size; ++i) {
        if (numbers[i] < *best) best = numbers + i;
    }
    return best;
}

// No const here: changing the numbers is the purpose of this function.
inline void remove_negatives(int* numbers, std::size_t size) {
    for (std::size_t i = 0; i < size; ++i) {
        if (numbers[i] < 0) numbers[i] = 0;
    }
}
