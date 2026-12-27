// deduction_quiz: solution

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

using answer1a = int;  // by_value(fixed)
// A copy may be changed, so const is dropped.
using answer1b = const int;  // by_ref(fixed)
// X becomes const int&. Otherwise a function could change a constant.
using answer1c = int;  // by_const_ref(fixed)
// The parameter's const covers it.
using answer1d = int&;  // by_forwarding_ref(number)
// Int& && collapses to int&: this is what makes std::forward work.
using answer1e = int;  // by_forwarding_ref(5)
// The parameter is int&&.
using answer1f = const char*;  // by_value("hi")
// The array decays to a pointer, its length is lost.
using answer1g = char[3];  // by_const_ref("hi")
// The full array type, with room for the closing zero.

// ---- Part 2: what is the type of the variable? ------------------------------

inline std::vector v2a{1, 2, 3};
using answer2a = std::vector<int>;

inline std::vector v2b(3, 'x');
using answer2b = std::vector<char>;
// Three times x.

inline std::pair v2c{1.5, "one"};
using answer2c = std::pair<double, const char*>;
// Not std::string: nobody mentioned it.

inline std::array v2d{1L, 2L};
using answer2d = std::array<long, 2>;
// The guide of std::array also counts the elements.

inline std::vector v2e{v2a};
using answer2e = std::vector<int>;
// Copying wins. With {v2a, v2a} it would be a vector of vectors. In generic code, better write the type.

// ---- Part 3: a class with a deduction guide ---------------------------------

template <typename T>
struct Labelled {
    T content;
    explicit Labelled(T c) : content(std::move(c)) {}
};

Labelled(const char*) -> Labelled<std::string>;

inline Labelled v3a(7);
using answer3a = Labelled<int>;
// From the constructor.

inline Labelled v3b("box");
using answer3b = Labelled<std::string>;
// From the guide. Without it: Labelled<const char*>, a pointer to memory somebody else owns.
