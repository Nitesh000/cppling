// const_pointers: What exactly is const?
//
// With a pointer, two things can be protected: the value it leads to, and the
// pointer itself. Read the type from right to left:
//
//     const char* a        a is a pointer to a char that is const
//     char* const b        b is a const pointer to a char
//
//                      change the value (*p = ...)   change the target (p = ...)
//     char*                    yes                          yes
//     const char*              no                           yes
//     char* const              yes                          no
//
// The first form is by far the most important. A parameter `const int*` promises:
// "I only read your data." Then callers can also pass data that is const, and
// the compiler reports every accident inside the function.
//
// YOUR TASK:
//   1. Correct the three type names at the top, so that they mean what their
//      comments say.
//   2. Make every function that only reads its data promise that in its
//      parameters and, where it returns a pointer, in its result. One function
//      really has to change the data, so leave its parameter alone.
//   3. While you do that, the compiler will show you a bug. Fix it.
//
// Check it:  ./cppling check const_pointers
// Stuck?     ./cppling hint const_pointers

#pragma once

#include <cstddef>

// The int can't be changed through the pointer, but the pointer can move on.
using ReadOnly = int*;

// The pointer always leads to the same int, and that int can be changed.
using Fixed = int*;

// Neither can be changed.
using Frozen = int*;

// Returns how many of the numbers are 0.
inline int count_zeros(int* numbers, std::size_t size) {
    int count = 0;
    for (std::size_t i = 0; i < size; ++i) {
        if (numbers[i] = 0) ++count;
    }
    return count;
}

// Returns a pointer to the smallest number. There is at least one.
inline int* smallest(int* numbers, std::size_t size) {
    int* best = numbers;
    for (std::size_t i = 1; i < size; ++i) {
        if (numbers[i] < *best) best = numbers + i;
    }
    return best;
}

// Sets every negative number to 0.
inline void remove_negatives(int* numbers, std::size_t size) {
    for (std::size_t i = 0; i < size; ++i) {
        if (numbers[i] < 0) numbers[i] = 0;
    }
}
