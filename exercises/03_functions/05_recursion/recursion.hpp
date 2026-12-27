// recursion: Bug hunt: the endless staircase
//
// A function may call itself. That is called recursion. It solves a small piece of the
// problem and leaves the rest to another call:
//
//     void count_down(int n) {
//         if (n < 0) { return; }        // 1. the base case: small enough, stop
//         std::cout << n << ' ';
//         count_down(n - 1);            // 2. a smaller version of the same problem
//     }
//
//     count_down(3)
//       prints 3, calls count_down(2)
//                   prints 2, calls count_down(1) ...
//
// Each call waits for the next one and needs memory for that, on the so-called stack. If
// the base case is missing, or is jumped over, the calls pile up until the memory is
// full. The program dies with a "stack overflow".
//
// YOUR TASK: each of the three functions has a bug. Repair them, and keep them
// recursive: no loops. Repair the crash first. As long as the program crashes, you
// can't see the results of the other tests.
//
// Check it:  ./cppling check recursion
// Stuck?     ./cppling hint recursion

#pragma once

#include <string>

// base * base * ... * base, `exponent` times. power(2, 10) is 1024, and power(x, 0) is
// always 1. The exponent is never negative.
inline long long power(long long base, int exponent) {
    if (exponent == 1) {
        return base;
    }
    return base * power(base, exponent - 1);
}

// All digits added up: sum_digits(1234) is 10. n is never negative.
inline int sum_digits(int n) {
    if (n < 10) {
        return n;
    }
    return sum_digits(n / 10);
}

// The text backwards: "abc" becomes "cba".
// text[0] is the first character, text.substr(1) is everything after it.
inline std::string backwards(const std::string& text) {
    if (text.empty()) {
        return "";
    }
    return text[0] + backwards(text.substr(1));
}
