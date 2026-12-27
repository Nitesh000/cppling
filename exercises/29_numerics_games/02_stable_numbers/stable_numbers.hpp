// stable_numbers: Bug hunt: correct formulas, wrong results
//
// Every function below is a formula straight from a school book. On paper they are
// right. On a computer each one fails for some input, because a double has about
// 16 decimal digits and not more.
//
// The most dangerous thing is CANCELLATION: subtracting two numbers that are
// almost equal. The good digits disappear, and the old rounding errors remain:
//
//       1.234567890123456
//     - 1.234567890123411
//     = 0.000000000000045      only two digits left, and they are doubtful
//
// The cure is nearly always another formula that gives the same on paper, but
// avoids the big numbers or the subtraction.
//
// YOUR TASK: the tests show inputs from real bug reports. Repair all four
// functions. Using a bigger type such as `long double` is not a repair: it is the
// same as double on many machines.
//
// Check it:  ./cppling check stable_numbers
// Stuck?     ./cppling hint stable_numbers

#pragma once

#include <algorithm>
#include <cmath>
#include <span>
#include <utility>

// The sum of all values.
inline double sum(std::span<const double> values) {
    double total = 0;
    for (double x : values) total += x;
    return total;
}

// The sample variance: how far the values are spread. Needs at least 2 values.
inline double variance(std::span<const double> values) {
    double total = 0;
    double squares = 0;
    for (double x : values) {
        total += x;
        squares += x * x;
    }
    const double n = static_cast<double>(values.size());
    return (squares - total * total / n) / (n - 1);
}

// The two solutions of x*x + b*x + c = 0, the smaller one first. The caller knows
// that there are two.
inline std::pair<double, double> solve_quadratic(double b, double c) {
    const double root = std::sqrt(b * b - 4 * c);
    return {(-b - root) / 2, (-b + root) / 2};
}

// Are the two numbers the same, apart from rounding errors?
inline bool nearly_equal(double a, double b) {
    return std::abs(a - b) < 1e-9;
}
