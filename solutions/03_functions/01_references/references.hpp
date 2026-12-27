// references: solution

#pragma once

#include <string>

#include "report.hpp"

// `score` is a reference, because the function is there to change it. `points` is
// only read, and an int is so small that a copy is the fastest way.
inline void add_points(int& score, int points) {
    score += points;
}
// In a call, add_points(score, 20) doesn't show that score will change. That is why
// many professionals prefer to return the new value: score = with_bonus(score, 20);

// Both have to be references. The standard library has this one: std::swap.
inline void swap_values(int& a, int& b) {
    int old_a{a};
    a = b;
    b = old_a;
}

// A copy is just right here: the function plays with its own number, and the
// caller's stays untouched.
inline int last_digit(int number) {
    number %= 10;
    return number;
}

// const& for big things you only read. The const is a promise to the caller, and
// it also makes constant and temporary reports possible: a plain Report& takes
// neither. This is the most common kind of parameter in C++.
inline int count_spaces(const Report& report) {
    int spaces{0};
    for (char c : report.text) {
        if (c == ' ') {
            ++spaces;
        }
    }
    return spaces;
}
