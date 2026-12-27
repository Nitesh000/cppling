// concepts: solution

#pragma once

#include <concepts>
#include <cstddef>
#include <string>

// Build new concepts from the ones in the library where you can. bool counts as
// an integral type, which is rarely what people mean by "a number".
template <typename T>
concept Number = (std::integral<T> || std::floating_point<T>) && !std::same_as<T, bool>;

// `const T&`: inside of the braces, s behaves like a const object.
template <typename T>
concept Shape = requires(const T& s) {
    { s.area() } -> std::convertible_to<double>;
    { s.name() } -> std::convertible_to<std::string>;
};

template <typename T>
concept NumberList = requires(const T& list) {
    list.begin();
    list.end();
    { list.size() } -> std::convertible_to<std::size_t>;
    typename T::value_type;
} && Number<typename T::value_type>;
// Beware: `requires { Number<X>; }` only checks that the expression compiles,
// not that it is true. Inside of the braces it would be `requires Number<X>;`.
// In real code, std::ranges::sized_range does most of this.

template <NumberList T>
double mean(const T& numbers) {
    if (numbers.size() == 0) return 0;
    double sum = 0;
    for (auto n : numbers) sum += static_cast<double>(n);
    return sum / static_cast<double>(numbers.size());
}

// The short form is nice when the name of the type is not needed. Each `auto`
// is a type of its own.
std::string larger(const Shape auto& a, const Shape auto& b) {
    return static_cast<double>(b.area()) > static_cast<double>(a.area()) ? b.name() : a.name();
}

// Compared with virtual functions: no base class, no pointer, no cost at run
// time. But a std::vector with different shapes still needs virtual functions
// or a std::variant.
