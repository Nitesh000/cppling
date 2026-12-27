// custom_formatter: solution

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
        // Compare with end() before every *it: for a plain "{}" the text may be empty.
        auto it = ctx.begin();
        if (it != ctx.end() && *it == 'c') {
            with_currency_ = true;
            ++it;
        }
        // Whatever comes now has to be the closing brace. That also refuses "cc".
        if (it != ctx.end() && *it != '}') throw std::format_error("Money knows only {} and {:c}");
        return it;
    }

    // The const is needed: one formatter may be used for several values.
    auto format(const Money& money, std::format_context& ctx) const {
        // -5 / 100 is 0, and 0 has no minus. So the sign is handled on its own.
        const long long cents = std::llabs(money.cents);
        return std::format_to(ctx.out(), "{}{}.{:02}{}", money.cents < 0 ? "-" : "", cents / 100, cents % 100,
                              with_currency_ ? " EUR" : "");
    }

private:
    bool with_currency_ = false;
};

// Inheriting gives us `parse`, with width, alignment and fill. We only choose the word
// and let the base class print it. For most enums and ids this is all you need.
template <>
struct std::formatter<Level> : std::formatter<std::string_view> {
    auto format(Level level, std::format_context& ctx) const {
        std::string_view word = "?";
        switch (level) {
            case Level::debug: word = "debug"; break;
            case Level::info: word = "info"; break;
            case Level::error: word = "error"; break;
        }
        return std::formatter<std::string_view>::format(word, ctx);
    }
};
