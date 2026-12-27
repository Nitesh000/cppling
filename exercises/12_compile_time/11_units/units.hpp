// units: Checkpoint: units that can't be mixed up
//
// In 1999 a spacecraft was lost at Mars: one program calculated in pounds, the
// other one expected newtons. To the computer both were just numbers. Let's
// teach the compiler about units, without making the program any slower.
//
// Every quantity here is made of metres, seconds and kilograms, each with an
// exponent. A speed is m^1 s^-1. The exponents become part of the type:
//
//     Quantity<1, 0, 0>    a length            Quantity<1, -1, 0>   a speed
//     Quantity<0, 1, 0>    a time              Quantity<1, -2, 1>   a force
//
//     length / time   ->   subtract the exponents   ->   speed
//     length + time   ->   no such operator         ->   doesn't compile
//
// At run time only a double is left. Libraries such as mp-units work like this,
// and std::chrono does something similar for time.
//
// YOUR TASK: everything here must also work at compile time.
//   1. Operators: + and - (only for the same unit), a unary -, comparisons with
//      == and < (and so on), quantity * quantity, quantity / quantity,
//      number * quantity, quantity * number and quantity / number.
//      Plain numbers must not turn into quantities by themselves.
//   2. Literals _m, _km, _s, _h, _kg, for whole numbers and for fractions:
//      5_km is 5000 m, 1.5_h is 5400 s.
//   3. a.in(unit) says how often `unit` fits into a: (90_km / 1_h).in(1_m / 1_s)
//      is the double 25. Only for a unit of the same kind.
//   4. The concept AnyQuantity: true for every Quantity type, also for a const
//      one or a reference to one.
//   5. root(q) is the square root: the root of an area is a length. It must
//      refuse quantities with an odd exponent. (std::sqrt can't run at compile
//      time yet, so this is the one function that doesn't have to.)
//   6. unit_name(q) returns text such as "m", "m s^-1" or "m s^-2 kg": always in
//      the order m, s, kg, without exponents of 0 and without "^1". For a plain
//      ratio it is "".
//
// Check it:  ./cppling check units
// Stuck?     ./cppling hint units

#pragma once

#include <string>

template <int Metre, int Second, int Kilogram>
class Quantity {
public:
    constexpr Quantity() = default;
    constexpr explicit Quantity(double value) : value_(value) {}

    // In metres, seconds and kilograms.
    constexpr double value() const { return value_; }

    // TODO: in, and the operators (as members, or as functions below)

private:
    double value_ = 0;
};

using Ratio = Quantity<0, 0, 0>;
using Length = Quantity<1, 0, 0>;
using Time = Quantity<0, 1, 0>;
using Mass = Quantity<0, 0, 1>;
using Area = Quantity<2, 0, 0>;
using Speed = Quantity<1, -1, 0>;
using Acceleration = Quantity<1, -2, 0>;
using Force = Quantity<1, -2, 1>;

// The literals are declared for you. Correct the ones that are wrong.
constexpr Length operator""_m(unsigned long long n) { return Length(static_cast<double>(n)); }
constexpr Length operator""_m(long double n) { return Length(static_cast<double>(n)); }
constexpr Length operator""_km(unsigned long long) { return Length(); }          // TODO
constexpr Length operator""_km(long double) { return Length(); }                 // TODO
constexpr Time operator""_s(unsigned long long) { return Time(); }               // TODO
constexpr Time operator""_s(long double) { return Time(); }                      // TODO
constexpr Time operator""_h(unsigned long long) { return Time(); }               // TODO
constexpr Time operator""_h(long double) { return Time(); }                      // TODO
constexpr Mass operator""_kg(unsigned long long) { return Mass(); }              // TODO
constexpr Mass operator""_kg(long double) { return Mass(); }                     // TODO

template <typename T>
concept AnyQuantity = false;  // TODO

// TODO: root

template <int M, int S, int K>
std::string unit_name(Quantity<M, S, K>) {
    return "?";  // TODO
}
