// The code under test. It is correct: write your tests, don't change it.
#pragma once

#include <concepts>
#include <cstddef>
#include <functional>
#include <type_traits>

// Types that can be the key of our hash map: they can be compared with ==, and
// std::hash knows them. Pointers are refused: they would be compared by address,
// which is almost always a mistake.
template <typename T>
concept Key = std::equality_comparable<T>
    && requires(const T& key) { { std::hash<T>{}(key) } -> std::convertible_to<std::size_t>; }
    && !std::is_pointer_v<T>;

// Functions that can be called with a const T& and answer with exactly bool.
template <typename F, typename T>
concept Filter = std::invocable<F, const T&>
    && std::same_as<std::invoke_result_t<F, const T&>, bool>;

// Types that can be sent as raw bytes. References and const types are refused.
template <typename T>
concept Packet = std::is_trivially_copyable_v<T>
    && std::is_object_v<T>
    && !std::is_const_v<T>;
