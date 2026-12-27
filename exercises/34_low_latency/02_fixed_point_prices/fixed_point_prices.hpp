// fixed_point_prices: Bug hunt: the missing cent
//
// 0.1 has no exact form in a double. So 0.1 + 0.2 is not 0.3, and a price of 1.15
// may turn into 1.1499999. For money this is not acceptable: books must balance to
// the last cent, and two computers must agree if a price is EQUAL to a limit.
//
// Exchanges therefore use whole numbers. They count in small units, here one
// ten-thousandth of a dollar:
//
//     "101.25"  ->  1012500        "0.0001"  ->  1        "-3.5"  ->  -35000
//
// Adding and comparing is then exact, and also fast. This is called FIXED POINT.
// Prices often have a TICK as well, the smallest allowed step. With a tick of 0.05
// there may be orders at 10.00 and 10.05, but not at 10.03.
//
// YOUR TASK: the functions below went through a double on their way, and also have
// some mistakes with negative numbers. Repair them.
//   - `parse_price`: an optional '-', at least one digit, then optionally a point and
//     1 to 4 digits. Anything else, or a number that doesn't fit, gives nullopt.
//   - `format_price`: with at least 2 and at most 4 digits after the point: "3.50",
//     "0.0001", "-0.25".
//   - `round_down` and `round_up`: to a multiple of the tick, towards minus and plus
//     infinity. A buyer must never pay more than intended, a seller never get less.
//
// Check it:  ./cppling check fixed_point_prices
// Stuck?     ./cppling hint fixed_point_prices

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
    const std::string copy(text);
    char* end = nullptr;
    const double value = std::strtod(copy.c_str(), &end);
    if (end == copy.c_str()) return std::nullopt;
    return static_cast<Price>(value * price_scale);
}

inline std::string format_price(Price price) {
    return std::format("{:.2f}", static_cast<double>(price) / price_scale);
}

// tick > 0
constexpr Price round_down(Price price, Price tick) {
    return price / tick * tick;
}

constexpr Price round_up(Price price, Price tick) {
    return price / tick * tick + tick;
}
