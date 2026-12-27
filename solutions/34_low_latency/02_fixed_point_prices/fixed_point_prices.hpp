// fixed_point_prices: solution

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

using Price = std::int64_t;  // in units of 1/10000
inline constexpr Price price_scale = 10'000;

inline std::optional<Price> parse_price(std::string_view text) {
    bool negative = false;
    if (text.starts_with('-')) {
        negative = true;
        text.remove_prefix(1);
    }

    // Collect all digits as one whole number and count those behind the point. No
    // double comes near it. A negative total reaches one number further than a
    // positive one, so count downwards from 0: then even the smallest Price works.
    constexpr Price lowest = std::numeric_limits<Price>::min();
    Price value = 0;
    const auto add_digit = [&value](int digit) {
        if (value < (lowest + digit) / 10) return false;  // value * 10 - digit won't fit
        value = value * 10 - digit;
        return true;
    };

    std::size_t before = 0, after = 0;
    bool point = false;
    for (char c : text) {
        if (c == '.' && !point) {
            point = true;
        } else if (c >= '0' && c <= '9') {
            ++(point ? after : before);
            if (after > 4 || !add_digit(c - '0')) return std::nullopt;
        } else {
            return std::nullopt;
        }
    }
    if (before == 0 || (point && after == 0)) return std::nullopt;
    for (; after < 4; ++after)
        if (!add_digit(0)) return std::nullopt;

    if (negative) return value;
    if (value == lowest) return std::nullopt;
    return -value;
}

inline std::string format_price(Price price) {
    // -0.25 is -2500: the whole part is 0, and a 0 has no sign. So take care of the
    // sign first. Unsigned arithmetic, because -lowest doesn't fit into a Price.
    const bool negative = price < 0;
    const std::uint64_t size = negative ? 0 - static_cast<std::uint64_t>(price) : static_cast<std::uint64_t>(price);
    std::string text = std::format("{}{}.{:04}", negative ? "-" : "", size / price_scale, size % price_scale);
    for (int i = 0; i < 2 && text.back() == '0'; ++i) text.pop_back();
    return text;
}

// tick > 0
constexpr Price round_down(Price price, Price tick) {
    // In C++ the division cuts towards zero, so the rest of -7 / 5 is -2. For
    // negative numbers one more step down is needed. Yes, prices can be negative:
    // oil was sold for -37 dollars in April 2020, and some systems broke.
    const Price rest = price % tick;
    return rest < 0 ? price - rest - tick : price - rest;
}

constexpr Price round_up(Price price, Price tick) {
    const Price rest = price % tick;
    return rest > 0 ? price - rest + tick : price - rest;
}
