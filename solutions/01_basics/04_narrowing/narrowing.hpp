// narrowing: solution

#pragma once

#include <cmath>

inline double average(int first, int second) {
    // One double is enough: the other side is converted automatically.
    // `static_cast<double>(first + second) / 2` says the same more loudly.
    // `static_cast<double>((first + second) / 2)` would come too late: the
    // fraction is already gone when the conversion happens.
    return (first + second) / 2.0;
}

inline double percent(int part, int whole) {
    // Multiplying first helps too: 100.0 * part is a double, so everything after
    // it is calculated with doubles.
    return 100.0 * part / whole;
}

inline int to_cents(double euros) {
    // Adding 0.5 and cutting off is a popular trick, but it is wrong for negative
    // numbers. std::lround is right for both. It returns a long, so we say with
    // static_cast that we want an int and know what we are doing.
    //
    // In real shops and banks, money is never kept in a double at all. It is
    // stored as whole cents from the start.
    return static_cast<int>(std::lround(euros * 100));
}
