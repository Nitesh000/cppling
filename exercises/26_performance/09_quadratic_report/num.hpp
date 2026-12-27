// A number that counts what is done with it. You don't need to change this file.
#pragma once

#include <compare>
#include <cstddef>
#include <functional>

struct Num {
    static inline long steps = 0;  // comparisons, additions, subtractions and hashes
    long value = 0;

    friend bool operator==(Num a, Num b) {
        ++steps;
        return a.value == b.value;
    }
    friend std::strong_ordering operator<=>(Num a, Num b) {
        ++steps;
        return a.value <=> b.value;
    }
    friend Num operator+(Num a, Num b) {
        ++steps;
        return {a.value + b.value};
    }
    friend Num operator-(Num a, Num b) {
        ++steps;
        return {a.value - b.value};
    }
    Num& operator+=(Num o) { return *this = *this + o; }
    Num& operator-=(Num o) { return *this = *this - o; }
};

template <>
struct std::hash<Num> {
    std::size_t operator()(Num n) const noexcept {
        ++Num::steps;
        return static_cast<std::size_t>(n.value) * 0x9e3779b97f4a7c15u;
    }
};
