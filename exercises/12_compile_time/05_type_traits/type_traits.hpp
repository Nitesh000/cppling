// type_traits: Functions for types
//
// A type trait is a small template that answers a question about a type, or
// turns one type into another. The library has over a hundred in <type_traits>.
// They look like magic, but most need only specialization:
//
//     template <typename T> struct IsVoid       { static constexpr bool value = false; };
//     template <>           struct IsVoid<void> { static constexpr bool value = true; };
//
//     template <typename T> struct RemovePointer     { using type = T; };
//     template <typename T> struct RemovePointer<T*> { using type = T; };
//
// The second kind maps a type to a type: RemovePointer<int*>::type is int. The
// pattern `T*` takes the type apart, and T is what remains.
//
// For lists of types you use a pack, and recursion: look at the first one, hand
// the rest to the same template.
//
// YOUR TASK: write your own versions, without the traits of the library. The
// general templates are there, the specializations are missing.
//   Same<A, B>::value              are both types exactly the same?
//   RemoveConst<T>::type           const int -> int
//   RemoveReference<T>::type       int& -> int, int&& -> int
//   Bare<T>::type                  without reference and const: const int& -> int
//   ArrayLength<T>::value          int[5] -> 5, and 0 for everything else
//   IsAnyOf<T, List...>::value     is T one of the others?
//   LargestType<List...>::type     the type with the largest sizeof, the first
//                                  one if several are equally large
//
// Check it:  ./cppling check type_traits
// Stuck?     ./cppling hint type_traits

#pragma once

#include <cstddef>

template <typename A, typename B>
struct Same {
    static constexpr bool value = false;
};

template <typename T>
struct RemoveConst {
    using type = T;
};

template <typename T>
struct RemoveReference {
    using type = T;
};

template <typename T>
struct Bare {
    using type = T;  // TODO
};

template <typename T>
struct ArrayLength {
    static constexpr std::size_t value = 0;
};

template <typename T, typename... List>
struct IsAnyOf {
    static constexpr bool value = false;  // TODO
};

template <typename First, typename... Rest>
struct LargestType {
    using type = First;  // TODO
};
