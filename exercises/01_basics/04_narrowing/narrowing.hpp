// narrowing: The lost fraction
//
// When C++ divides two whole numbers, the result is a whole number too: 9 / 4 is
// 2, and the rest is thrown away. As soon as one side is a double, you get 2.25.
// Putting a double into an int also cuts off the fraction, without a word.
// That is called narrowing. Braces don't allow it, = does:
//
//     int a = 3.99;                      // a is 3. Oops.
//     int b{3.99};                       // error: good, the compiler tells us
//     double d = static_cast<double>(9); // convert on purpose: 9.0
//     long r = std::lround(3.99);        // round to the nearest: 4
//
// The code below is in functions. A function is a named piece of code: values go
// in through the parentheses, and `return` hands the result back. The tests in
// narrowing_test.cpp call them. (`inline` is needed for functions in a .hpp file.
// Chapter 3 explains it.)
//
// YOUR TASK: all three functions compile, but give wrong results. Repair the
// calculations. Leave the first line of each function as it is.
//
// Check it:  ./cppling check narrowing
// Stuck?     ./cppling hint narrowing

#pragma once

#include <cmath>

// The average of two marks: 1 and 2 give 1.5.
inline double average(int first, int second) {
    return (first + second) / 2;
}

// How many percent `part` is of `whole`: 1 of 4 is 25.
inline double percent(int part, int whole) {
    return part / whole * 100;
}

// Money as whole cents: 2.50 euros are 250 cents.
// Most fractions can't be stored exactly in a double: 19.99 is really
// 19.989999999999998..., so round to the nearest cent.
inline int to_cents(double euros) {
    int cents = euros * 100;
    return cents;
}
