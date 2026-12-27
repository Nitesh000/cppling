// overloads: One name, several functions
//
// Two functions may have the same name if their parameters differ. That is called
// overloading. The compiler looks at the arguments and picks the best match:
//
//     void play(const Song& song);
//     void play(const Film& film);
//
//     play(my_song);     // the first one
//
// A perfect match always wins. If there is none, C++ tries conversions, and it
// prefers those that are built into the language to those that come from a library.
// That leads to a famous surprise. Text in quotes, such as "hi", isn't a
// std::string. Its type is an old one from C: const char*, a pointer to the first
// character. A pointer can be converted to bool by the language itself, but a
// std::string has to be built by the library. Guess who wins.
//
// YOUR TASK: complete the family of `describe` functions, so that all tests pass:
//   - int: "the number 7" (this one is finished)
//   - double: always with 2 digits after the point: "the number 2.50"
//   - bool: "yes" or "no"
//   - text: "the text 'hi' with 2 characters". This has to work for a std::string
//     and for text in quotes. You will need one more function than there is now.
//
// Check it:  ./cppling check overloads
// Stuck?     ./cppling hint overloads

#pragma once

#include <format>
#include <string>

inline std::string describe(int value) {
    return std::format("the number {}", value);
}

inline std::string describe(double value) {
    // TODO
    return std::format("{}", value);
}

inline std::string describe(bool value) {
    // TODO
    return std::format("{}", value);
}

inline std::string describe(const std::string& value) {
    // TODO
    return value;
}
