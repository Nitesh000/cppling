#include "money_format.hpp"

#include <doctest/doctest.h>

#include <format>
#include <string>
#include <string_view>

namespace {
// vformat reads the format while the program runs. So a mistake is an exception that a
// test can show, and not a compile error.
std::string text(std::string_view format, const auto&... values) {
    try {
        return std::vformat(format, std::make_format_args(values...));
    } catch (const std::format_error& e) {
        return "format_error";
    }
}
}  // namespace

TEST_CASE("money has two digits behind the point") {
    CHECK(text("{}", Money{1234}) == "12.34");
    CHECK(text("{}", Money{1200}) == "12.00");
    CHECK(text("{}", Money{5}) == "0.05");
    CHECK(text("{}", Money{0}) == "0.00");
}

TEST_CASE("a negative amount has one minus, in front") {
    CHECK(text("{}", Money{-1234}) == "-12.34");
    CHECK_MESSAGE(text("{}", Money{-5}) == "-0.05", "the minus must not get lost when there are no whole euros");
}

TEST_CASE("c adds the currency") {
    CHECK(text("{:c}", Money{1234}) == "12.34 EUR");
    CHECK(text("{:c}", Money{-5}) == "-0.05 EUR");
}

TEST_CASE("money works in the middle of a text, several times") {
    CHECK(text("pay {} now, {:c} later.", Money{100}, Money{250}) == "pay 1.00 now, 2.50 EUR later.");
    CHECK(text("{1:c} {0:}", Money{1}, Money{2}) == "0.02 EUR 0.01");
}

TEST_CASE("unknown formats are refused") {
    CHECK(text("{:x}", Money{1}) == "format_error");
    CHECK(text("{:cc}", Money{1}) == "format_error");
    CHECK(text("{:10}", Money{1}) == "format_error");
}

TEST_CASE("a level is a word") {
    CHECK(text("{}", Level::debug) == "debug");
    CHECK(text("{}", Level::info) == "info");
    CHECK(text("{}", Level::error) == "error");
}

TEST_CASE("a level can be aligned like text") {
    CHECK(text("[{:>6}]", Level::info) == "[  info]");
    CHECK(text("[{:<6}]", Level::error) == "[error ]");
    CHECK(text("[{:*^7}]", Level::debug) == "[*debug*]");
}

TEST_CASE("both also work with a format that the compiler checks") {
    CHECK(std::format("{}: {}", Level::info, Money{995}) == "info: 9.95");
}
