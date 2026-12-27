// if_constexpr: solution

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

template <typename T>
inline constexpr bool is_vector = false;
template <typename T>
inline constexpr bool is_vector<std::vector<T>> = true;

// Variable templates with a partial specialization: the shortest way to ask
// "is this type made from that template?".
template <typename T>
inline constexpr bool is_optional = false;
template <typename T>
inline constexpr bool is_optional<std::optional<T>> = true;

template <typename T>
inline constexpr bool is_pair = false;
template <typename A, typename B>
inline constexpr bool is_pair<std::pair<A, B>> = true;

template <typename T>
inline constexpr bool always_false = false;

template <typename T>
std::size_t packed_size(const T& value) {
    // Every `else if` needs its own constexpr. It is easy to forget one.
    if constexpr (std::is_arithmetic_v<T> || std::is_enum_v<T>) {
        return sizeof(T);
    } else if constexpr (std::is_same_v<T, std::string>) {
        return 4 + value.size();
    } else if constexpr (is_vector<T>) {
        std::size_t total = 4;
        for (const auto& item : value) total += packed_size(item);
        return total;
    } else if constexpr (is_optional<T>) {
        return 1 + (value ? packed_size(*value) : 0);
    } else if constexpr (is_pair<T>) {
        return packed_size(value.first) + packed_size(value.second);
    } else {
        // A plain static_assert(false) used to fail even in a branch that is
        // never taken, so older code needs this always_false trick.
        static_assert(always_false<T>, "packed_size doesn't know this type");
    }
}

// if constexpr or specialization? Use `if constexpr` when you know all cases.
// It keeps them in one place. Use specializations (the JSON exercise) when
// users should be able to add their own types without touching your code.
