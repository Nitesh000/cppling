// type_traits: solution

#pragma once

#include <cstddef>

template <typename A, typename B>
struct Same {
    static constexpr bool value = false;
};
// Fits only when both parameters are the same type.
template <typename T>
struct Same<T, T> {
    static constexpr bool value = true;
};

template <typename T>
struct RemoveConst {
    using type = T;
};
template <typename T>
struct RemoveConst<const T> {
    using type = T;
};

template <typename T>
struct RemoveReference {
    using type = T;
};
template <typename T>
struct RemoveReference<T&> {
    using type = T;
};
template <typename T>
struct RemoveReference<T&&> {
    using type = T;
};

// The order matters: `const int&` is a reference to something const, not a
// const type. Only when the reference is gone can the const be removed. The
// library calls this std::remove_cvref_t.
template <typename T>
struct Bare {
    using type = typename RemoveConst<typename RemoveReference<T>::type>::type;
};

template <typename T>
struct ArrayLength {
    static constexpr std::size_t value = 0;
};
template <typename T, std::size_t N>
struct ArrayLength<T[N]> {
    static constexpr std::size_t value = N;
};

// A fold expression instead of recursion: shorter, and faster to compile.
template <typename T, typename... List>
struct IsAnyOf {
    static constexpr bool value = (Same<T, List>::value || ...);
};

// Helper: chooses one of two types (std::conditional).
template <bool Condition, typename Yes, typename No>
struct Choose {
    using type = Yes;
};
template <typename Yes, typename No>
struct Choose<false, Yes, No> {
    using type = No;
};

// The end of the recursion is the general template: one type is left.
template <typename First, typename... Rest>
struct LargestType {
    using type = First;
};
template <typename First, typename Second, typename... Rest>
struct LargestType<First, Second, Rest...> {
    using type = typename LargestType<
        typename Choose<(sizeof(First) >= sizeof(Second)), First, Second>::type, Rest...>::type;
};
// std::variant asks nearly the same question to find out how much memory it
// needs. In your own code, use the traits of the library: some of them (such as
// std::is_trivially_copyable) can't be written without help from the compiler.
