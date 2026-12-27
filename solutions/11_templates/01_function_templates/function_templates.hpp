// function_templates: solution

#pragma once

#include <stdexcept>
#include <vector>

// Templates may be defined in several source files, so they need no `inline`.
template <typename T>
T largest(const std::vector<T>& values) {
    if (values.empty()) throw std::invalid_argument("largest: no values");
    // A pointer avoids copying each new best element.
    const T* best = &values[0];
    // `best < v` instead of `v > best`: by convention, generic C++ code asks
    // for as little as possible, and compares with < only. The standard
    // library does the same (std::max_element, std::sort, std::map).
    for (const T& v : values)
        if (*best < v) best = &v;
    return *best;
}

// Two type parameters. With `const T& wanted` the call count_equal(words, "a")
// fails: the first argument says T is std::string, the second one says T is
// char[2], and the compiler does not choose between them. Another way is
// `const std::type_identity_t<T>& wanted`: then only the first argument counts
// for the deduction, and the second one is converted.
template <typename T, typename U>
int count_equal(const std::vector<T>& values, const U& wanted) {
    int count = 0;
    for (const T& v : values)
        if (v == wanted) ++count;
    return count;
}
