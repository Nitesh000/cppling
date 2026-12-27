// autodiff: solution

#pragma once

#include <cmath>

struct Dual {
    double value = 0;
    double slope = 0;

    constexpr Dual() = default;
    // Not explicit on purpose: `2 * x` should turn the 2 into a constant.
    constexpr Dual(double v, double s = 0) : value(v), slope(s) {}
};

// Free functions, so that both sides can be converted: 2 * x and x * 2.
constexpr Dual operator+(Dual a, Dual b) { return {a.value + b.value, a.slope + b.slope}; }
constexpr Dual operator-(Dual a, Dual b) { return {a.value - b.value, a.slope - b.slope}; }
constexpr Dual operator-(Dual a) { return {-a.value, -a.slope}; }
constexpr Dual operator*(Dual a, Dual b) { return {a.value * b.value, a.slope * b.value + a.value * b.slope}; }
constexpr Dual operator/(Dual a, Dual b) {
    return {a.value / b.value, (a.slope * b.value - a.value * b.slope) / (b.value * b.value)};
}

// Each of these is "outer derivative times inner slope": the chain rule. Because
// every function does its own part, nested functions work by themselves.
inline Dual sin(Dual a) { return {std::sin(a.value), std::cos(a.value) * a.slope}; }
inline Dual cos(Dual a) { return {std::cos(a.value), -std::sin(a.value) * a.slope}; }
inline Dual exp(Dual a) {
    const double e = std::exp(a.value);
    return {e, e * a.slope};
}
inline Dual sqrt(Dual a) {
    const double root = std::sqrt(a.value);
    return {root, a.slope / (2 * root)};
}

// Comparisons look at the value only: they decide which way the program goes.
constexpr bool operator<(Dual a, Dual b) { return a.value < b.value; }
constexpr bool operator>(Dual a, Dual b) { return a.value > b.value; }

template <class F>
double derivative(F f, double x) {
    return f(Dual{x, 1}).slope;
}

template <class F>
double find_zero(F f, double start) {
    double x = start;
    for (int i = 0; i < 100; ++i) {
        const Dual y = f(Dual{x, 1});  // one call gives both the value and the slope
        const double step = y.value / y.slope;
        x -= step;
        if (std::abs(step) < 1e-12) break;
    }
    return x;
}

// This is "forward mode": one run per input variable. A neural network has millions
// of inputs and one output, so PyTorch and TensorFlow use "reverse mode". It records
// all operations and then goes through them backwards once, for all inputs together.
// That is what "backpropagation" means.
