// fmt_receipt: Print a receipt
//
// std::format came from a library: {fmt}. The original is still ahead. It works
// with older compilers, prints lists, colours text, and is very fast. That is
// why you find it in so many projects.
//
//     fmt::format("{:>8.2f}", 3.14159)           "    3.14"
//     fmt::format("{:*<{}}", "ab", width)        the width is a parameter, too
//     fmt::format("{}", fmt::join(list, " + "))  "1 + 2 + 3"   (fmt/ranges.h)
//
// To print your own type, specialise fmt::formatter. `parse` reads what stands
// after the colon, `format` writes. If you derive from the formatter of a text,
// you inherit parse, and with it all the options for width and alignment:
//
//     template <>
//     struct fmt::formatter<Point> : fmt::formatter<std::string_view> {
//         auto format(const Point& p, format_context& ctx) const {
//             return formatter<std::string_view>::format(some_text, ctx);
//         }
//     };
//
// YOUR TASK:
// 1. Money: 1250 cents of EUR print as "12.50 EUR", -5 cents as "-0.05 EUR".
//    Width, alignment and fill must work: "{:>12}".
// 2. receipt: one line per item, see the comment there.
//
// Check it:  ./cppling check fmt_receipt
// Stuck?     ./cppling hint fmt_receipt
#pragma once

#include <fmt/format.h>
#include <fmt/ranges.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

struct Money {
    std::int64_t cents = 0;
    std::string currency = "EUR";
};

struct Item {
    std::string name;
    Money price;
    std::vector<std::string> tags;
};

template <>
struct fmt::formatter<Money> : fmt::formatter<std::string_view> {
    auto format(const Money& money, format_context& ctx) const {
        // TODO
        (void)money;
        return formatter<std::string_view>::format("?", ctx);
    }
};

// Every line has exactly `width` characters (if the texts fit): the name on the
// left, the price on the right, dots in between. Tags follow the name in
// brackets. Every line ends with '\n'. With width 30:
//
//     Tea (green, organic)..4.50 EUR
//     Cup..................12.00 EUR
inline std::string receipt(const std::vector<Item>& items, int width) {
    // TODO
    (void)items;
    (void)width;
    return "";
}
