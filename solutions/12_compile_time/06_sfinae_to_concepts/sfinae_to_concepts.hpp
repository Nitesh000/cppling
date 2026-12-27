// sfinae_to_concepts: solution

#pragma once

#include <concepts>
#include <cstddef>
#include <string>
#include <type_traits>

// Six lines of has_size become one requirement that reads like the code it
// allows. The error message will name it: "constraint HasSize not satisfied".
template <typename T>
concept HasSize = requires(const T& container) { container.size(); };

// Written with std::integral || ..., so that the compiler can see that every
// integral type is Arithmetic. With std::is_arithmetic_v<T> it would not: only
// concepts can be compared, not plain bools, and show(5) would be ambiguous.
template <typename T>
concept Arithmetic = std::integral<T> || std::floating_point<T>;

template <Arithmetic T>
T half(T x) {
    return static_cast<T>(x / 2);
}

template <std::integral T>
std::string show(T x) {
    return "whole " + std::to_string(x);
}
// No "but not integral" any more: the more precise version wins by itself.
template <Arithmetic T>
std::string show(T x) {
    return "number " + std::to_string(x);
}

template <HasSize T>
std::size_t length(const T& container) {
    return container.size();
}
