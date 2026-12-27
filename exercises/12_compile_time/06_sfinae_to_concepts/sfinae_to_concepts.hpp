// sfinae_to_concepts: Old spells, new words
//
// Before C++20 there were no concepts, but there was a trick. If the compiler
// tries a template and the declaration makes no sense for a type, that is no
// error: it silently ignores the template. "Substitution failure is not an
// error" is called SFINAE. std::enable_if_t<condition> produces such a failure
// on purpose:
//
//     template <typename T, typename = std::enable_if_t<std::is_class_v<T>>>
//     void inspect(const T& x);          // the old way
//
//     template <typename T>
//         requires std::is_class_v<T>
//     void inspect(const T& x);          // the new way
//
// You will meet the old way in nearly every larger code base, so you must be
// able to read it. It has weak points: it is hard to read, the error messages
// are poor, and because the condition hides in an additional template parameter,
// callers can switch it off: `inspect<int, void>(5)`.
//
// YOUR TASK: rewrite this file with concepts. No enable_if, no void_t, no
// additional template parameters. Each function keeps one parameter, T.
// All calls must accept and refuse the same types as today, and return the same
// results. The two versions of `show` can become simpler: the order of
// std::integral and "any arithmetic type" is known to the compiler, if you
// build one concept from the other.
//
// Check it:  ./cppling check sfinae_to_concepts
// Stuck?     ./cppling hint sfinae_to_concepts

#pragma once

#include <cstddef>
#include <string>
#include <type_traits>
#include <utility>

// Does T have a member function size()?
template <typename T, typename = void>
struct has_size : std::false_type {};
template <typename T>
struct has_size<T, std::void_t<decltype(std::declval<const T&>().size())>> : std::true_type {};

// Half of a number. Refuses everything else.
template <typename T, typename = std::enable_if_t<std::is_arithmetic_v<T>>>
T half(T x) {
    return static_cast<T>(x / 2);
}

// "whole 5" for integers, "number 2.500000" for other arithmetic types.
template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
std::string show(T x) {
    return "whole " + std::to_string(x);
}
template <typename T, std::enable_if_t<std::is_arithmetic_v<T> && !std::is_integral_v<T>, int> = 0>
std::string show(T x) {
    return "number " + std::to_string(x);
}

// The number of elements, for everything that has a size().
template <typename T, std::enable_if_t<has_size<T>::value, int> = 0>
std::size_t length(const T& container) {
    return container.size();
}
