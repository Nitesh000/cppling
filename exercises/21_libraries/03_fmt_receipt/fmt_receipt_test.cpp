#include "fmt_receipt.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>

TEST_CASE("money prints with two decimals and its currency") {
    CHECK(fmt::format("{}", Money{1250}) == "12.50 EUR");
    CHECK(fmt::format("{}", Money{5}) == "0.05 EUR");
    CHECK(fmt::format("{}", Money{0, "USD"}) == "0.00 USD");
    CHECK(fmt::format("{}", Money{100'000'000'001}) == "1000000000.01 EUR");
}

TEST_CASE("negative money has its sign in front, even below one") {
    CHECK(fmt::format("{}", Money{-1250}) == "-12.50 EUR");
    CHECK(fmt::format("{}", Money{-5}) == "-0.05 EUR");
}

TEST_CASE("the usual options work for money") {
    CHECK(fmt::format("[{:>12}]", Money{1250}) == "[   12.50 EUR]");
    CHECK(fmt::format("[{:<12}]", Money{1250}) == "[12.50 EUR   ]");
    CHECK(fmt::format("[{:*^13}]", Money{1250}) == "[**12.50 EUR**]");
    CHECK(fmt::format("[{:>{}}]", Money{1250}, 10) == "[ 12.50 EUR]");
}

TEST_CASE("a receipt has straight edges") {
    std::vector<Item> items{{"Tea", {450}, {"green", "organic"}}, {"Cup", {1200}, {}}, {"Voucher", {-500}, {"gift"}}};
    CHECK(receipt(items, 30) ==
          "Tea (green, organic)..4.50 EUR\n"
          "Cup..................12.00 EUR\n"
          "Voucher (gift).......-5.00 EUR\n");
    CHECK(receipt({{"Cup", {1200}, {}}}, 15) == "Cup...12.00 EUR\n");
    CHECK(receipt({}, 30) == "");
}

TEST_CASE("texts that are too long are not cut off") {
    CHECK(receipt({{"A very long name", {100}, {}}}, 10) == "A very long name1.00 EUR\n");
}
