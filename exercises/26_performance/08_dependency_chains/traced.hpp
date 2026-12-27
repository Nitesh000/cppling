// A number that knows how long the CPU has to wait for it. You don't need to change this file.
//
// depth is the length of the longest chain of calculations that must happen one after the other. The CPU can work on
// independent calculations at the same time, but no CPU can shorten a chain.
#pragma once

#include <algorithm>

struct Traced {
    static inline int operations = 0;
    double value = 0;
    int depth = 0;

    Traced() = default;
    Traced(double v) : value(v) {}

    friend Traced operator+(Traced a, Traced b) { return next(a.value + b.value, a, b); }
    friend Traced operator*(Traced a, Traced b) { return next(a.value * b.value, a, b); }
    Traced& operator+=(Traced o) { return *this = *this + o; }

private:
    static Traced next(double value, Traced a, Traced b) {
        ++operations;
        Traced r(value);
        r.depth = std::max(a.depth, b.depth) + 1;
        return r;
    }
};
