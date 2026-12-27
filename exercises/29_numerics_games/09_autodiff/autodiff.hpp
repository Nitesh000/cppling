// autodiff: The computer does your calculus
//
// The DERIVATIVE of a function says how fast it changes at a point: its slope.
// Neural networks are trained with derivatives, and engineers use them to find the
// best shape of a wing. You could estimate one with (f(x+h) - f(x)) / h, but that
// loses about half of the digits. There is a trick that is exact.
//
// Calculate with pairs: a value, and how fast this value changes. A pair like that
// is called a DUAL NUMBER. Every operation follows a rule from school:
//
//     (u + v)' = u' + v'                 sin(u)'  =  cos(u) * u'
//     (u * v)' = u' * v + u * v'         exp(u)'  =  exp(u) * u'
//     (u / v)' = (u' * v - u * v') / (v * v)
//
// Give the operators to C++, and ANY generic function calculates its own
// derivative while it runs, loops and ifs included:
//
//     auto f = [](auto x) { return x * x; };
//     f(Dual{3, 1})      // value 9, slope 6. The 1 says "x changes as fast as x".
//
// A constant such as 2 never changes, so its slope is 0.
//
// YOUR TASK: complete the operators and functions for Dual, then
//   - `derivative(f, x)`: the slope of f at x
//   - `find_zero(f, start)`: Newton's method. Follow the slope down to zero, again
//     and again: x = x - f(x) / f'(x). Stop when a step is smaller than 1e-12, or
//     after 100 steps, and return x.
//
// Check it:  ./cppling check autodiff
// Stuck?     ./cppling hint autodiff

#pragma once

#include <cmath>

struct Dual {
    double value = 0;
    double slope = 0;

    constexpr Dual() = default;
    // Not explicit on purpose: `2 * x` should turn the 2 into a constant.
    constexpr Dual(double v, double s = 0) : value(v), slope(s) {}
};

constexpr Dual operator+(Dual a, Dual b) { return {a.value + b.value, 0}; }  // TODO: slope
constexpr Dual operator-(Dual a, Dual b) { return {a.value - b.value, 0}; }  // TODO: slope
constexpr Dual operator-(Dual a) { return {-a.value, 0}; }                   // TODO: slope
constexpr Dual operator*(Dual a, Dual b) { return {a.value * b.value, 0}; }  // TODO: slope
constexpr Dual operator/(Dual a, Dual b) { return {a.value / b.value, 0}; }  // TODO: slope

inline Dual sin(Dual a) { return {std::sin(a.value), 0}; }    // TODO: slope
inline Dual cos(Dual a) { return {std::cos(a.value), 0}; }    // TODO: slope
inline Dual exp(Dual a) { return {std::exp(a.value), 0}; }    // TODO: slope
inline Dual sqrt(Dual a) { return {std::sqrt(a.value), 0}; }  // TODO: slope

// Comparisons look at the value only: they decide which way the program goes.
constexpr bool operator<(Dual a, Dual b) { return a.value < b.value; }
constexpr bool operator>(Dual a, Dual b) { return a.value > b.value; }

template <class F>
double derivative(F f, double x) {
    (void)f, (void)x;
    return 0;  // TODO
}

template <class F>
double find_zero(F f, double start) {
    (void)f;
    return start;  // TODO
}
