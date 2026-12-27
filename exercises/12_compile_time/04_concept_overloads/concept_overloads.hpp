// concept_overloads: The best match wins
//
// Several templates can have the same name when their constraints differ. If
// more than one fits, the compiler takes the one that demands more:
//
//     template <typename T>
//     concept Bird = requires(T b) { b.sing(); };
//     template <typename T>
//     concept FlyingBird = Bird<T> && requires(T b) { b.fly(); };
//
//     void travel(Bird auto& b);           // penguins
//     void travel(FlyingBird auto& b);     // sparrows: FlyingBird includes Bird
//
// This only works if one concept is built from the other with &&. Two concepts
// that know nothing of each other make the call ambiguous.
//
// The standard library uses this to choose faster ways for better types.
//
// YOUR TASK:
//   1. `has(container, value)` looks at every element. That is right for a
//      vector, but a set or a map can answer much faster: they have a member
//      function `contains`. Complete the concept Lookup (a range whose
//      `contains(value)` returns something convertible to bool), and add a
//      second version of `has` that uses it. Leave the first version as it is.
//   2. `kind_of(x)` returns "something". Add versions with library concepts:
//      "integer" for std::integral, "signed integer" for std::signed_integral,
//      "fraction" for std::floating_point.
//
// Check it:  ./cppling check concept_overloads
// Stuck?     ./cppling hint concept_overloads

#pragma once

#include <concepts>
#include <ranges>
#include <string>

template <typename C, typename V>
concept Lookup = false;  // TODO

template <std::ranges::input_range C, typename V>
bool has(const C& container, const V& value) {
    for (const auto& item : container)
        if (item == value) return true;
    return false;
}

template <typename T>
std::string kind_of(const T&) {
    return "something";
}
