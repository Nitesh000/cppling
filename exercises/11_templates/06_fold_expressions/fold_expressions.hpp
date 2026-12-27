// fold_expressions: Any number of arguments
//
// `std::make_unique`, `std::format` and `emplace_back` accept any number of
// arguments of any types. They use a parameter pack, written with three dots:
//
//     template <typename... Args>             // zero or more types
//     void f(const Args&... args) {           // one parameter for each
//         std::size_t n = sizeof...(args);    // how many there are
//         g(args...);                         // unpack: g(a, b, c)
//         g(h(args)...);                      // unpack: g(h(a), h(b), h(c))
//     }
//
// A fold expression puts an operator between all elements. The parentheses are
// part of it:
//
//     (args * ...)              a * (b * c)
//     (... * args)              (a * b) * c
//     (1 * ... * args)          ((1 * a) * b) * c     also works for no arguments
//     (print(args), ...)        print(a), print(b), print(c)
//
// The last one uses the comma operator: do this for each argument, from left to
// right.
//
// YOUR TASK: write these functions without loops over a container and without
// recursion.
//   sum(1, 2.5, 3)              6.5, and sum() is 0
//   is_one_of(x, 1, 5, 7)       true if x equals one of the others
//   push_all(list, a, b, c)     appends all values to the vector. Temporaries
//                               are moved, not copied.
//   join(", ", "a", 1, 2.5)     "a, 1, 2.5": everything that `<<` can print,
//                               with the separator in between
//
// Check it:  ./cppling check fold_expressions
// Stuck?     ./cppling hint fold_expressions

#pragma once

#include <sstream>
#include <string>
#include <utility>
#include <vector>

template <typename... Args>
auto sum(const Args&... args) {
    // TODO
    return static_cast<int>(sizeof...(args));
}

template <typename T, typename... Options>
bool is_one_of(const T& value, const Options&... options) {
    (void)value, (void)sizeof...(options);  // TODO
    return false;
}

template <typename T, typename... Args>
void push_all(std::vector<T>& list, Args&&... args) {
    (void)list, (void)sizeof...(args);  // TODO
}

template <typename... Args>
std::string join(const std::string& separator, const Args&... args) {
    std::ostringstream out;
    (void)separator, (void)sizeof...(args);  // TODO
    return out.str();
}
