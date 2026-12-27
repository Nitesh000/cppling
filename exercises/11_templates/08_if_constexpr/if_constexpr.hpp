// if_constexpr: Branches that disappear
//
// Before a program sends data over the network, it wants to know how many bytes
// it needs. `packed_size` answers that for many types with one template.
//
// The problem: with a normal `if`, every branch must compile for every T, even
// if it can never run. For an int, `value.size()` makes no sense. `if constexpr`
// decides at compile time, and the branches not taken are thrown away:
//
//     template <typename T>
//     void show(const T& x) {
//         if constexpr (std::is_pointer_v<T>)
//             std::cout << *x;        // not compiled for an int
//         else
//             std::cout << x;
//     }
//
// The condition must be a constant: a type trait from <type_traits>, or a test
// of your own, such as `is_vector` below.
//
// The packed format:
//     numbers, bool, enums     sizeof(T)
//     std::string              4 bytes for the length + 1 for each character
//     std::vector<T>           4 bytes for the length + the size of each element
//     std::optional<T>         1 byte (is there a value?) + the size of the value,
//                              if there is one
//     std::pair<A, B>          the size of both parts
//
// YOUR TASK: the function doesn't compile. Repair it, then add the branches for
// std::optional and std::pair. Any other type should stop the compiler with the
// message at the end of the function.
//
// Check it:  ./cppling check if_constexpr
// Stuck?     ./cppling hint if_constexpr

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// False for all types, except the ones covered by the specialization.
template <typename T>
inline constexpr bool is_vector = false;
template <typename T>
inline constexpr bool is_vector<std::vector<T>> = true;

template <typename T>
inline constexpr bool always_false = false;

template <typename T>
std::size_t packed_size(const T& value) {
    if (std::is_arithmetic_v<T> || std::is_enum_v<T>) {
        return sizeof(T);
    } else if (std::is_same_v<T, std::string>) {
        return 4 + value.size();
    } else if (is_vector<T>) {
        std::size_t total = 4;
        for (const auto& item : value) total += packed_size(item);
        return total;
    } else {
        static_assert(always_false<T>, "packed_size doesn't know this type");
    }
}
