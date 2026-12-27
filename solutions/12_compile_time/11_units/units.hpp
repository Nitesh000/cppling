// units: solution

#pragma once

#include <cmath>
#include <compare>
#include <string>
#include <type_traits>

template <int Metre, int Second, int Kilogram>
class Quantity {
public:
    constexpr Quantity() = default;
    // explicit is what keeps `length + 5` from compiling.
    constexpr explicit Quantity(double value) : value_(value) {}

    constexpr double value() const { return value_; }

    // The parameter is a Quantity with the same exponents: nothing else fits.
    constexpr double in(Quantity unit) const { return value_ / unit.value_; }

    // Friends defined in the class ("hidden friends") are normal functions, but
    // are only considered when one of the arguments is a Quantity. That keeps
    // error messages short.
    friend constexpr Quantity operator+(Quantity a, Quantity b) { return Quantity(a.value_ + b.value_); }
    friend constexpr Quantity operator-(Quantity a, Quantity b) { return Quantity(a.value_ - b.value_); }
    friend constexpr Quantity operator-(Quantity a) { return Quantity(-a.value_); }

    friend constexpr Quantity operator*(Quantity a, double n) { return Quantity(a.value_ * n); }
    friend constexpr Quantity operator*(double n, Quantity a) { return a * n; }
    friend constexpr Quantity operator/(Quantity a, double n) { return Quantity(a.value_ / n); }

    // <=> creates < <= > >=, and the default version creates == as well.
    friend constexpr auto operator<=>(Quantity, Quantity) = default;

private:
    double value_ = 0;
};

// The heart of it: the compiler calculates with the exponents.
template <int M1, int S1, int K1, int M2, int S2, int K2>
constexpr auto operator*(Quantity<M1, S1, K1> a, Quantity<M2, S2, K2> b) {
    return Quantity<M1 + M2, S1 + S2, K1 + K2>(a.value() * b.value());
}
template <int M1, int S1, int K1, int M2, int S2, int K2>
constexpr auto operator/(Quantity<M1, S1, K1> a, Quantity<M2, S2, K2> b) {
    return Quantity<M1 - M2, S1 - S2, K1 - K2>(a.value() / b.value());
}

using Ratio = Quantity<0, 0, 0>;
using Length = Quantity<1, 0, 0>;
using Time = Quantity<0, 1, 0>;
using Mass = Quantity<0, 0, 1>;
using Area = Quantity<2, 0, 0>;
using Speed = Quantity<1, -1, 0>;
using Acceleration = Quantity<1, -2, 0>;
using Force = Quantity<1, -2, 1>;

// 5_km uses the first version, 5.0_km the second one. In a library they would
// be in a namespace, so that users decide whether they want the suffixes.
constexpr Length operator""_m(unsigned long long n) { return Length(static_cast<double>(n)); }
constexpr Length operator""_m(long double n) { return Length(static_cast<double>(n)); }
constexpr Length operator""_km(unsigned long long n) { return Length(static_cast<double>(n) * 1000); }
constexpr Length operator""_km(long double n) { return Length(static_cast<double>(n) * 1000); }
constexpr Time operator""_s(unsigned long long n) { return Time(static_cast<double>(n)); }
constexpr Time operator""_s(long double n) { return Time(static_cast<double>(n)); }
constexpr Time operator""_h(unsigned long long n) { return Time(static_cast<double>(n) * 3600); }
constexpr Time operator""_h(long double n) { return Time(static_cast<double>(n) * 3600); }
constexpr Mass operator""_kg(unsigned long long n) { return Mass(static_cast<double>(n)); }
constexpr Mass operator""_kg(long double n) { return Mass(static_cast<double>(n)); }

// The usual pair: a trait that knows the pattern, and a concept around it.
template <typename T>
inline constexpr bool is_quantity = false;
template <int M, int S, int K>
inline constexpr bool is_quantity<Quantity<M, S, K>> = true;

template <typename T>
concept AnyQuantity = is_quantity<std::remove_cvref_t<T>>;

// A constraint and not a static_assert, so that other code can ask whether a
// root exists. In C++, -1 % 2 is -1, so compare with 0 and not with 1.
template <int M, int S, int K>
    requires(M % 2 == 0 && S % 2 == 0 && K % 2 == 0)
Quantity<M / 2, S / 2, K / 2> root(Quantity<M, S, K> q) {
    return Quantity<M / 2, S / 2, K / 2>(std::sqrt(q.value()));
}

template <int M, int S, int K>
std::string unit_name(Quantity<M, S, K>) {
    std::string name;
    auto add = [&name](const char* symbol, int exponent) {
        if (exponent == 0) return;
        if (!name.empty()) name += ' ';
        name += symbol;
        if (exponent != 1) name += "^" + std::to_string(exponent);
    };
    add("m", M);
    add("s", S);
    add("kg", K);
    return name;
}

// Tests that run whenever somebody includes this file.
static_assert((90_km / 1_h).in(1_m / 1_s) == 25);
