// charconv_speed: Numbers without the baggage
//
// There are many ways to turn text into a number. Most do more than you want: they
// allocate memory, respect the language settings of the computer, or throw exceptions.
// std::stoi("12abc") is even happy, and returns 12.
//
// <charconv> has the bare tools. They work on characters that are already there, and
// allocate nothing. JSON parsers and databases use them.
//
//     int value = 0;
//     auto [end, error] = std::from_chars(first, last, value);
//     // error == std::errc{}                      it worked
//     // error == std::errc::invalid_argument      no number at the start
//     // error == std::errc::result_out_of_range   too big
//     // `end` points behind the last character it used. Is that where you expected it?
//
//     char buffer[16];
//     auto [end, error] = std::to_chars(buffer, buffer + 16, 255);     // not ended by '\0'!
//
// YOUR TASK: both functions work with string streams, and allocate again and again.
// Rewrite them so that they allocate nothing. The tests count. Also, sum_csv accepts text
// that its comment forbids: correct that as well.
//
// Check it:  ./cppling check charconv_speed
// Stuck?     ./cppling hint charconv_speed

#pragma once

#include <charconv>
#include <cstddef>
#include <optional>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>

// The sum of whole numbers with commas between them: "10,-20,30" is 20. Returns nothing
// if one of the parts isn't exactly an int: no spaces, no plus, no other characters, not
// empty, not too big. An empty text is a sum without numbers: 0.
inline std::optional<long long> sum_csv(std::string_view text) {
    std::stringstream in{std::string(text)};
    long long sum = 0;
    for (std::string part; std::getline(in, part, ',');) {
        try {
            sum += std::stoi(part);
        } catch (const std::exception&) {
            return std::nullopt;
        }
    }
    return sum;
}

// Appends the numbers to `out`, with commas between them. When `out` has enough room
// already, nothing is allocated.
inline void append_csv(std::string& out, std::span<const int> numbers) {
    std::ostringstream text;
    for (std::size_t i = 0; i < numbers.size(); ++i) text << (i ? "," : "") << numbers[i];
    out += text.str();
}
