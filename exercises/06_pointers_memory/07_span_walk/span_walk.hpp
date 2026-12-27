// span_walk: Walking through memory
//
// The elements of an array or a vector lie side by side, so you can walk from one
// to the next with a pointer. `p + 1` is the next ELEMENT, however many bytes it
// needs, and `p[i]` is short for `*(p + i)`:
//
//     char word[3] = {'t', 'e', 'a'};
//
//       word    word+1  word+2  word+3
//        v       v       v       v
//     [ 't'   | 'e'   | 'a'   ]
//
// The place right behind the last element may be used as a stop sign, but never
// read. A range [first, last) contains `first`, and stops before `last`. When
// both are equal, it is empty.
//
// A pointer doesn't know how many elements follow, and forgotten sizes have
// caused thousands of security holes. `std::span` stores the pointer AND the size.
// It copies nothing, and works with arrays, vectors and parts of them:
//
//     void clear(std::span<char> letters) { for (char& c : letters) c = ' '; }
//
//     s.size()   s[0]   s.empty()   s.front()   s.back()
//     s.first(2)          // a span of the first two elements
//     s.subspan(1, 2)     // two elements, starting at position 1
//
// Use `std::span<const char>` to look only.
//
// YOUR TASK: write `sum` with pointers, and the other three with spans.
//
// Check it:  ./cppling check span_walk
// Stuck?     ./cppling hint span_walk

#pragma once

#include <cstddef>
#include <span>

// Adds up the numbers in the range [first, last). Use only pointers: no index,
// no span.
inline int sum(const int* first, const int* last) {
    // TODO
    return first == last ? 1 : 0;
}

// Doubles every number, in place.
inline void double_all(std::span<int> numbers) {
    // TODO
    for (int n : numbers) {
        n = n * 2;
        (void)n;
    }
}

// Returns the numbers without the zeros at the start and at the end. Zeros in the
// middle stay. The result is a part of the same memory, not a copy.
inline std::span<const int> trim_zeros(std::span<const int> numbers) {
    // TODO
    return numbers;
}

// Looks at every group of `width` neighbours and returns the highest sum:
//     best_group of {1, 5, 6, 2} with width 2 is 11, from 5 + 6.
// Returns 0 when width is 0 or larger than the number of elements.
inline int best_group(std::span<const int> numbers, std::size_t width) {
    // TODO
    return width > numbers.size() ? -1 : 0;
}
