// concept_overloads: solution

#pragma once

#include <concepts>
#include <ranges>
#include <string>

// Built from input_range with &&, so the compiler knows that Lookup demands
// more. Without that part, a call with a std::set would be ambiguous.
template <typename C, typename V>
concept Lookup = std::ranges::input_range<C> && requires(const C& container, const V& value) {
    { container.contains(value) } -> std::convertible_to<bool>;
};

template <std::ranges::input_range C, typename V>
bool has(const C& container, const V& value) {
    for (const auto& item : container)
        if (item == value) return true;
    return false;
}

template <typename C, typename V>
    requires Lookup<C, V>
bool has(const C& container, const V& value) {
    return container.contains(value);
}
// `if constexpr (Lookup<C, V>)` inside of one function would do as well. With
// overloads, others can add versions without changing yours.

template <typename T>
std::string kind_of(const T&) {
    return "something";
}

// A constrained version beats one without constraints.
std::string kind_of(const std::integral auto&) { return "integer"; }

// In the library, signed_integral is defined as integral<T> && (signed). That
// is why an int, which fits both, ends up here.
std::string kind_of(const std::signed_integral auto&) { return "signed integer"; }

std::string kind_of(const std::floating_point auto&) { return "fraction"; }
