// deduction_quiz: Quiz: which type is it?
//
// When you call a template without <...>, the compiler works out the types from
// the arguments. Library authors have to know the rules by heart:
//
//     template <typename T> void f(T x);          by value: a copy. References and
//                                                 outer const are dropped, arrays
//                                                 become pointers.
//     template <typename T> void f(T& x);         T is the exact type, with const
//     template <typename T> void f(const T& x);   T is the type without the const
//     template <typename T> void f(T&& x);        T is `X&` for something with a
//                                                 name, and `X` for a temporary
//
// The same works for classes, from the arguments of the constructor: this is
// called CTAD, class template argument deduction. `std::pair p{1, 'x'}` is a
// std::pair<int, char>. If the result would be unpractical, the author of a
// class can add a deduction guide, a rule of the form `Class(X) -> Class<Y>;`.
//
// YOUR TASK: predict the types. Replace each NotAnswered by a type, for example
//     using answer0 = std::vector<const int*>;
// Change only the answers.
//
// Check it:  ./cppling check deduction_quiz
// Stuck?     ./cppling hint deduction_quiz

#pragma once

#include <array>
#include <string>
#include <utility>
#include <vector>

struct NotAnswered;

// Each function returns its T, packed into a small tag type.
template <typename T>
struct Tag {
    using type = T;
};

template <typename T> Tag<T> by_value(T);
template <typename T> Tag<T> by_ref(T&);
template <typename T> Tag<T> by_const_ref(const T&);
template <typename T> Tag<T> by_forwarding_ref(T&&);

inline int number = 1;
inline const int fixed = 2;

// ---- Part 1: what is T? -----------------------------------------------------

using answer1a = NotAnswered;  // by_value(fixed)
using answer1b = NotAnswered;  // by_ref(fixed)
using answer1c = NotAnswered;  // by_const_ref(fixed)
using answer1d = NotAnswered;  // by_forwarding_ref(number)
using answer1e = NotAnswered;  // by_forwarding_ref(5)
using answer1f = NotAnswered;  // by_value("hi")
using answer1g = NotAnswered;  // by_const_ref("hi")

// ---- Part 2: what is the type of the variable? ------------------------------

inline std::vector v2a{1, 2, 3};
using answer2a = NotAnswered;

inline std::vector v2b(3, 'x');
using answer2b = NotAnswered;

inline std::pair v2c{1.5, "one"};
using answer2c = NotAnswered;

inline std::array v2d{1L, 2L};
using answer2d = NotAnswered;

inline std::vector v2e{v2a};
using answer2e = NotAnswered;

// ---- Part 3: a class with a deduction guide ---------------------------------

template <typename T>
struct Labelled {
    T content;
    explicit Labelled(T c) : content(std::move(c)) {}
};

Labelled(const char*) -> Labelled<std::string>;

inline Labelled v3a(7);
using answer3a = NotAnswered;

inline Labelled v3b("box");
using answer3b = NotAnswered;
