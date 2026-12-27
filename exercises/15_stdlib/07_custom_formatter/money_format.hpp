// custom_formatter: Teach std::format your types
//
// std::format can print your own types, once you tell it how. You specialise
// std::formatter and write two functions:
//
//     template <>
//     struct std::formatter<Point> {
//         constexpr auto parse(std::format_parse_context& ctx) {
//             return ctx.begin();                 // nothing between : and }
//         }
//         auto format(const Point& p, std::format_context& ctx) const {
//             return std::format_to(ctx.out(), "({}, {})", p.x, p.y);
//         }
//     };
//
// `parse` reads what stands behind the colon. For "{:x}" ctx.begin() points to the x.
// It stores what it learned in members, and returns an iterator to the closing }. If
// there is no colon, ctx.begin() may already be the end, or point to the }. For things
// it doesn't know, it throws std::format_error. For a normal std::format call `parse`
// runs in the *compiler*, so a wrong format is a compile error!
//
// If you only turn your type into a text, there is a shortcut. Inherit from
// std::formatter<std::string_view>: its `parse` understands {:>10} and all the others.
//
// YOUR TASK:
//   Money   "{}" gives 12.34 and "{:c}" gives 12.34 EUR. Always two digits for the cents,
//           a minus in front of negative amounts. Everything else behind the colon is an
//           error.
//   Level   prints debug, info or error, and supports width and alignment as text does.
//
// Check it:  ./cppling check custom_formatter
// Stuck?     ./cppling hint custom_formatter

#pragma once

#include <cstdlib>
#include <format>
#include <string_view>

struct Money {
    long long cents = 0;
};

enum class Level { debug, info, error };

template <>
struct std::formatter<Money> {
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();  // TODO
    }

    auto format(const Money& money, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "{}", money.cents);  // TODO
    }
};

template <>
struct std::formatter<Level> {
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();  // TODO
    }

    auto format(Level level, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "{}", static_cast<int>(level));  // TODO
    }
};
