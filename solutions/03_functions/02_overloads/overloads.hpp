// overloads: solution

#pragma once

#include <format>
#include <string>

inline std::string describe(int value) {
    return std::format("the number {}", value);
}

inline std::string describe(double value) {
    return std::format("the number {:.2f}", value);
}

inline std::string describe(bool value) {
    // condition ? a : b is a small `if` that has a value.
    return value ? "yes" : "no";
}

inline std::string describe(const std::string& value) {
    return std::format("the text '{}' with {} characters", value, value.size());
}

// Without this function, describe("hi") calls the bool version: a pointer that
// points somewhere counts as true. With it, text in quotes has a perfect match. We
// build a std::string and pass the work on, so the sentence exists only once.
//
// Overloads should all do "the same thing" for different types. If they do
// different things, give them different names. The Core Guidelines also advise
// against overloads that take both a bool and a pointer or text, for exactly the
// reason you have just seen.
inline std::string describe(const char* value) {
    return describe(std::string{value});
}
