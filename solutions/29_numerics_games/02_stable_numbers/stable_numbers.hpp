// stable_numbers: solution

#pragma once

#include <algorithm>
#include <cmath>
#include <span>
#include <utility>

// The sum of all values.
inline double sum(std::span<const double> values) {
    // Compensated summation (Neumaier's version of Kahan's algorithm). `lost`
    // collects what each addition had to round away. It costs four operations
    // per value instead of one. (-ffast-math would "simplify" lost to 0!)
    double total = 0;
    double lost = 0;
    for (double x : values) {
        const double next = total + x;
        if (std::abs(total) >= std::abs(x))
            lost += (total - next) + x;  // the low digits of x were lost
        else
            lost += (x - next) + total;  // the low digits of total were lost
        total = next;
    }
    return total + lost;
}

// The sample variance: how far the values are spread. Needs at least 2 values.
inline double variance(std::span<const double> values) {
    // Welford's algorithm. It keeps the mean and updates it, so only small
    // differences from the mean are squared. It also needs just one pass, so it
    // works on endless streams of measurements.
    double mean = 0;
    double squares = 0;
    double n = 0;
    for (double x : values) {
        ++n;
        const double before = x - mean;
        mean += before / n;
        squares += before * (x - mean);
    }
    return squares / (n - 1);
}

// The two solutions of x*x + b*x + c = 0, the smaller one first. The caller knows
// that there are two.
inline std::pair<double, double> solve_quadratic(double b, double c) {
    const double root = std::sqrt(b * b - 4 * c);
    // One of `-b + root` and `-b - root` subtracts two similar numbers. Calculate
    // the other one, where both parts have the same sign, and get its partner
    // from x1 * x2 = c.
    const double q = b >= 0 ? (-b - root) / 2 : (-b + root) / 2;
    return std::minmax({q, c / q});
}

// Are the two numbers the same, apart from rounding errors?
inline bool nearly_equal(double a, double b) {
    // The allowed error grows with the numbers. Near zero a relative error makes
    // no sense, so there is a small absolute one too. There is no perfect
    // epsilon: choose both limits for the numbers in YOUR program.
    const double difference = std::abs(a - b);
    return difference <= 1e-12 || difference <= 1e-9 * std::max(std::abs(a), std::abs(b));
}
