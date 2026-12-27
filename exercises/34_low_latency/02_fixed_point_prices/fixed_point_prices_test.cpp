#include "fixed_point_prices.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace {
Price parsed(const std::string& text) {
    const auto p = parse_price(text);
    REQUIRE_MESSAGE(p.has_value(), "\"", text, "\" is a good price");
    return *p;
}
}  // namespace

TEST_CASE("prices are parsed exactly") {
    CHECK(parsed("101.25") == 1'012'500);
    CHECK(parsed("7") == 70'000);
    CHECK(parsed("0.0001") == 1);
    CHECK(parsed("1.15") == 11'500);
    CHECK(parsed("0.0003") == 3);
    CHECK(parsed("-3.5") == -35'000);
    CHECK(parsed("-0.25") == -2'500);
    CHECK(parsed("007.10") == 71'000);
}

TEST_CASE("every price from 0.0000 to 9.9999 survives") {
    int wrong = 0;
    std::string example;
    for (Price p = 0; p < 100'000; ++p) {
        std::string digits = std::to_string(100'000 + p).substr(1);
        const std::string text = digits.substr(0, 1) + "." + digits.substr(1);
        if (parse_price(text) != p) {
            if (wrong++ == 0) example = text;
        }
    }
    CHECK_MESSAGE(wrong == 0, wrong, " prices come out wrong, the first one is ", example);
}

TEST_CASE("text that is not a price is refused") {
    for (const std::string& text : std::vector<std::string>{"", "-", ".", "abc", "1.", ".5", "1.2.3", "1.23456", "1,50", " 1", "1 ", "1e5", "--1", "+1",
                             "0x10", "nan", "inf", "12abc"}) {
        CAPTURE(text);
        CHECK_FALSE(parse_price(text).has_value());
    }
}

TEST_CASE("numbers that don't fit are refused") {
    CHECK(parsed("922337203685477.5807") == std::numeric_limits<Price>::max());
    CHECK(parsed("-922337203685477.5808") == std::numeric_limits<Price>::min());
    CHECK_FALSE(parse_price("922337203685477.5808").has_value());
    CHECK_FALSE(parse_price("-922337203685477.5809").has_value());
    CHECK_FALSE(parse_price("99999999999999999999999").has_value());
}

TEST_CASE("prices are written with 2 to 4 digits") {
    CHECK(format_price(1'012'500) == "101.25");
    CHECK(format_price(35'000) == "3.50");
    CHECK(format_price(0) == "0.00");
    CHECK(format_price(1) == "0.0001");
    CHECK(format_price(12'340) == "1.234");
    CHECK(format_price(10'010) == "1.001");
}

TEST_CASE("the sign is never lost") {
    CHECK(format_price(-2'500) == "-0.25");
    CHECK(format_price(-35'001) == "-3.5001");
    CHECK(format_price(std::numeric_limits<Price>::min()) == "-922337203685477.5808");
}

TEST_CASE("big prices keep all their digits") {
    CHECK(format_price(9'007'199'254'740'993) == "900719925474.0993");
}

TEST_CASE("rounding to a tick") {
    const Price tick = 500;  // 0.05
    CHECK(round_down(100'300, tick) == 100'000);
    CHECK(round_up(100'300, tick) == 100'500);
    CHECK_MESSAGE(round_down(100'500, tick) == 100'500, "a price on a tick stays where it is");
    CHECK_MESSAGE(round_up(100'500, tick) == 100'500, "a price on a tick stays where it is");
    CHECK(round_up(0, tick) == 0);
}

TEST_CASE("rounding below zero keeps its direction") {
    CHECK_MESSAGE(round_down(-300, 500) == -500, "down means towards minus infinity");
    CHECK_MESSAGE(round_up(-300, 500) == 0, "up means towards plus infinity");
    CHECK(round_down(-1'000, 500) == -1'000);
    CHECK(round_up(-1'000, 500) == -1'000);
    CHECK(round_up(-1'200, 500) == -1'000);
}
