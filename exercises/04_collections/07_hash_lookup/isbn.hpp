// The number on the back of a book. It counts how often two numbers are
// compared, so that the tests can see how much work your code does.
// You don't need to change this file.
#pragma once

#include <cstddef>
#include <functional>

struct Isbn {
    int value = 0;

    inline static long comparisons = 0;

    friend bool operator==(const Isbn& a, const Isbn& b) {
        ++comparisons;
        return a.value == b.value;
    }
};

// Tells std::unordered_set and std::unordered_map how to turn an Isbn into the
// number of a drawer.
template <>
struct std::hash<Isbn> {
    std::size_t operator()(const Isbn& isbn) const noexcept { return std::hash<int>{}(isbn.value); }
};
