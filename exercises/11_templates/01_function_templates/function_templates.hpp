// function_templates: Write it once
//
// These functions exist in three copies that differ only in a type. That is
// three places to repair for every bug, and it still doesn't work for `long`.
//
// A template is a pattern for functions. The compiler fills in the types when
// it sees a call, and generates one real function for each combination:
//
//     template <typename T>
//     T twice(const T& x) {
//         return x + x;
//     }
//
//     twice(21);                    // T is int
//     twice(1.5);                   // T is double
//     twice<std::string>("ab");     // T is std::string, because you said so
//
// The type only has to support what the function does with it, here `+` and
// copying. Templates belong into headers: the compiler needs the whole pattern
// wherever it is used.
//
// YOUR TASK: replace the overloads by ONE template `largest` and ONE template
// `count_equal`. They must work for every type that has `<` (largest) or `==`
// (count_equal). All calls that work today must go on working, for example
// count_equal(words, "a") with a vector of std::string.
//
// Check it:  ./cppling check function_templates
// Stuck?     ./cppling hint function_templates

#pragma once

#include <stdexcept>
#include <string>
#include <vector>

inline int largest(const std::vector<int>& values) {
    if (values.empty()) throw std::invalid_argument("largest: no values");
    int best = values[0];
    for (int v : values)
        if (v > best) best = v;
    return best;
}

inline double largest(const std::vector<double>& values) {
    if (values.empty()) throw std::invalid_argument("largest: no values");
    double best = values[0];
    for (double v : values)
        if (v > best) best = v;
    return best;
}

inline std::string largest(const std::vector<std::string>& values) {
    if (values.empty()) throw std::invalid_argument("largest: no values");
    std::string best = values[0];
    for (const std::string& v : values)
        if (v > best) best = v;
    return best;
}

inline int count_equal(const std::vector<int>& values, int wanted) {
    int count = 0;
    for (int v : values)
        if (v == wanted) ++count;
    return count;
}

inline int count_equal(const std::vector<std::string>& values, const std::string& wanted) {
    int count = 0;
    for (const std::string& v : values)
        if (v == wanted) ++count;
    return count;
}
