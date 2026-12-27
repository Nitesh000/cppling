// fmt_receipt: solution
#pragma once

#include <fmt/format.h>
#include <fmt/ranges.h>

#include <algorithm>
#include <cstdint>
#include <iterator>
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
        // The sign separately: -5 / 100 is 0, and a zero has lost its minus.
        // No floating point numbers: money must be exact.
        const char* sign = money.cents < 0 ? "-" : "";
        const auto cents = money.cents < 0 ? 0 - static_cast<std::uint64_t>(money.cents)
                                           : static_cast<std::uint64_t>(money.cents);
        const auto text = fmt::format("{}{}.{:02} {}", sign, cents / 100, cents % 100, money.currency);
        // The base class pads and aligns the finished text as a whole. Writing
        // to ctx.out() directly would be faster, but would ignore the width.
        return formatter<std::string_view>::format(text, ctx);
    }
};

inline std::string receipt(const std::vector<Item>& items, int width) {
    std::string out;
    for (const Item& item : items) {
        std::string label = item.name;
        if (!item.tags.empty()) label += fmt::format(" ({})", fmt::join(item.tags, ", "));
        // The price gets the rest of the line, filled with dots on the left. A
        // width of 0 is allowed and means "as long as needed", a negative one
        // would throw.
        const int rest = std::max(0, width - static_cast<int>(label.size()));
        // format_to appends to the string, without a temporary one.
        fmt::format_to(std::back_inserter(out), "{}{:.>{}}\n", label, item.price, rest);
    }
    return out;
}
