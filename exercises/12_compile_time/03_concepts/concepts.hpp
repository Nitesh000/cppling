// concepts: Say what you need
//
// A template accepts every type, and complains deep inside if the type doesn't
// fit. The result is pages of error messages. A concept is a named list of
// requirements, checked at the call:
//
//     template <typename T>
//     concept Animal = requires(const T& a, int n) {
//         a.eat(n);                                    // must compile
//         { a.legs() } -> std::convertible_to<int>;    // and return an int or so
//         typename T::Food;                            // this type must exist
//     };
//
//     template <Animal T> void feed(const T& a);       // three ways
//     void feed(const Animal auto& a);                 // to write
//     template <typename T> requires Animal<T> ...     // the same
//
//     static_assert(Animal<Dog>);                      // a concept is a yes or no
//
// Nothing in `requires { ... }` is executed. The library has many concepts
// ready: std::integral, std::floating_point, std::same_as, std::copyable...
// They can be combined with && and ||.
//
// YOUR TASK:
//   1. Number: integers and floating-point types, but not bool.
//   2. Shape: x.area() gives something convertible to double, and x.name()
//      something convertible to std::string. Both work on a const object.
//   3. NumberList: has begin() and end(), a size() convertible to std::size_t,
//      and a member type value_type that is a Number.
//   4. mean: the average of a NumberList as a double, 0 for an empty one. Allow
//      nothing else as argument.
//   5. larger: returns the name of the shape with the larger area (the first
//      one if they are equal). The shapes can have different types.
//
// Check it:  ./cppling check concepts
// Stuck?     ./cppling hint concepts

#pragma once

#include <concepts>
#include <cstddef>
#include <string>

template <typename T>
concept Number = true;  // TODO

template <typename T>
concept Shape = true;  // TODO

template <typename T>
concept NumberList = true;  // TODO

template <typename T>  // TODO: constrain T
double mean(const T& numbers) {
    (void)numbers;  // TODO
    return -1;
}

template <typename A, typename B>  // TODO: constrain A and B
std::string larger(const A& a, const B& b) {
    (void)a, (void)b;  // TODO
    return "";
}
