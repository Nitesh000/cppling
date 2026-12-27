// colour_literal: solution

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

constexpr int hex_digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    // At run time an exception. At compile time an error message that points
    // to this line, with the text next to it.
    throw std::invalid_argument("a colour has only the digits 0-9 and a-f");
}

// constexpr, not consteval: the same code serves both worlds, and has to be
// tested only once.
constexpr Colour parse_colour(std::string_view text) {
    if ((text.size() != 7 && text.size() != 4) || text[0] != '#')
        throw std::invalid_argument("a colour looks like #ff8800 or #f80");

    const std::size_t digits = text.size() == 7 ? 2 : 1;
    auto part = [&](std::size_t index) {
        const int high = hex_digit(text[1 + index * digits]);
        const int low = hex_digit(text[index * digits + digits]);  // the same digit in the short form
        return static_cast<std::uint8_t>(high * 16 + low);
    };
    return {part(0), part(1), part(2)};
}

// consteval: with constexpr, "#gg0000"_rgb in an ordinary expression might
// compile, and throw when the program runs. std::format checks its format
// strings with the same technique.
consteval Colour operator""_rgb(const char* text, std::size_t length) { return parse_colour({text, length}); }

constexpr Colour mix(Colour a, Colour b) {
    // uint8_t + uint8_t is an int, so 255 + 255 doesn't overflow.
    auto middle = [](std::uint8_t x, std::uint8_t y) { return static_cast<std::uint8_t>((x + y) / 2); };
    return {middle(a.red, b.red), middle(a.green, b.green), middle(a.blue, b.blue)};
}

static_assert("#f80"_rgb == Colour{255, 136, 0});
