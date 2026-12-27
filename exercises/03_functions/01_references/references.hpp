// references: Copy, original, or just looking?
//
// You have called functions already. Now you decide what they look like:
//
//     int add(int a, int b) { return a + b; }
//     ^ type of the result  ^ parameters: each one with its type
//
// Normally a parameter is a copy of what the caller passed. Changing the copy
// doesn't touch the original. An & makes it a reference: a second name for the
// caller's own variable. So there are three common ways to take a parameter:
//
//     void f(int x)                  // a copy. For small things: int, double, bool, char
//     void f(std::string& x)         // the original. The function wants to change it
//     void f(const std::string& x)   // the original, for reading only. No copy, no changes
//
// The last one is for big things, such as texts and lists, because copying them
// takes time and memory. (`void` means: this function returns nothing.)
//
// YOUR TASK: the code inside the functions is fine. What is wrong is how they take
// their parameters. Change only the parameter lists.
//
// Check it:  ./cppling check references
// Stuck?     ./cppling hint references

#pragma once

#include <string>

#include "report.hpp"

// Adds points to the caller's score.
inline void add_points(int score, int points) {
    score += points;
}

// Swaps the two values: afterwards the caller's a holds the old b, and b the old a.
inline void swap_values(int a, int b) {
    int old_a{a};
    a = b;
    b = old_a;
}

// The last digit of a number, 7 for 1237. The caller's number must stay as it is.
inline int last_digit(int& number) {
    number %= 10;
    return number;
}

// Counts the spaces in a report. The report can be very long, so it must not be
// copied. It must not be changed either, and constant reports are welcome too.
inline int count_spaces(Report report) {
    int spaces{0};
    for (char c : report.text) {
        if (c == ' ') {
            ++spaces;
        }
    }
    return spaces;
}
