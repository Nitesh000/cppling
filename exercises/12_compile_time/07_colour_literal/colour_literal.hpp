// colour_literal: Typing mistakes that don't compile
//
// Web designers write colours as #ff8800: two hexadecimal digits each for red,
// green and blue (ff is 255). A wrong colour in a text is usually found by a
// user. We can let the compiler read the text, and refuse to build the program.
//
// Two ingredients. A literal operator gives a suffix a meaning:
//
//     consteval int operator""_dozen(unsigned long long n) {
//         if (n > 1000) throw std::out_of_range("that is a lot of eggs");
//         return static_cast<int>(n) * 12;
//     }
//     int eggs = 3_dozen;         // 36
//     int more = 5000_dozen;      // does not compile
//
// And `consteval`: the function always runs at compile time, where a `throw`
// that is reached is a compile error. For texts, the operator receives a
// pointer and a length: `operator""_x(const char* text, std::size_t length)`.
//
// YOUR TASK:
//   1. parse_colour reads "#ff8800", in upper or lower case, and the short form
//      "#f80", where every digit counts twice (f80 means ff8800). For everything
//      else it throws std::invalid_argument. It must work at compile time and at
//      run time, for example for the text from a settings file.
//   2. The literal: "#ff8800"_rgb is a Colour. It must never run at run time.
//   3. mix returns the colour in the middle of two colours: for each part
//      (a + b) / 2, rounded down. Also at compile time.
//
// Check it:  ./cppling check colour_literal
// Stuck?     ./cppling hint colour_literal

#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string_view>

struct Colour {
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
    bool operator==(const Colour&) const = default;
};

inline Colour parse_colour(std::string_view text) {
    (void)text;  // TODO
    return {};
}

inline Colour operator""_rgb(const char* text, std::size_t length) {
    (void)text, (void)length;  // TODO
    return {};
}

inline Colour mix(Colour a, Colour b) {
    (void)a, (void)b;  // TODO
    return {};
}
