#include "expected_chain.hpp"

#include <doctest/doctest.h>

#include <expected>
#include <string>

namespace {
Shop sample() { return Shop({{"apples", {30, 10}}, {"melon", {250, 1}}}); }

std::string show(OrderError e) {
    switch (e) {
        case OrderError::bad_format: return "bad_format";
        case OrderError::bad_amount: return "bad_amount";
        case OrderError::unknown_item: return "unknown_item";
        case OrderError::sold_out: return "sold_out";
    }
    return "?";
}
std::string show(const std::expected<Order, OrderError>& o) {
    return o ? std::to_string(o->amount) + " of " + o->item : show(o.error());
}
std::string show(const std::expected<int, OrderError>& n) { return n ? std::to_string(*n) : show(n.error()); }
}  // namespace

TEST_CASE("parse_order reads an amount and an item") {
    CHECK(show(parse_order("3 apples")) == "3 of apples");
    CHECK(show(parse_order("12 red apples")) == "12 of red apples");
}

TEST_CASE("parse_order explains what is wrong") {
    for (std::string text : {"", "apples", "3", "3 ", "3apples", " 3 apples", "x3 apples", "-3 apples",
                             "99999999999 apples"}) {
        CAPTURE(text);
        CHECK(show(parse_order(text)) == "bad_format");
    }
    CHECK(show(parse_order("0 apples")) == "bad_amount");
}

TEST_CASE("reserve takes goods out of the stock") {
    Shop shop = sample();
    CHECK(show(shop.reserve({4, "apples"})) == "4 of apples");
    CHECK(shop.stock("apples") == 6);
    CHECK_MESSAGE(show(shop.reserve({6, "apples"})) == "6 of apples", "the last six may be sold too");
    CHECK(shop.stock("apples") == 0);
}

TEST_CASE("reserve reports what is not possible") {
    Shop shop = sample();
    CHECK(show(shop.reserve({1, "pears"})) == "unknown_item");
    CHECK(show(shop.reserve({2, "melon"})) == "sold_out");
    CHECK_MESSAGE(shop.stock("melon") == 1, "a failed reservation takes nothing");
}

TEST_CASE("total_cents runs all steps") {
    Shop shop = sample();
    CHECK(show(shop.total_cents("3 apples")) == "90");
    CHECK(show(shop.total_cents("1 melon")) == "250");
    CHECK(shop.stock("apples") == 7);
}

TEST_CASE("total_cents returns the first error") {
    Shop shop = sample();
    CHECK(show(shop.total_cents("melon")) == "bad_format");
    CHECK(show(shop.total_cents("0 pears")) == "bad_amount");
    CHECK(show(shop.total_cents("1 pears")) == "unknown_item");
    CHECK(show(shop.total_cents("11 apples")) == "sold_out");
    CHECK(shop.stock("apples") == 10);
}

TEST_CASE("the receipt is made for people") {
    Shop shop = sample();
    CHECK(shop.receipt("3 apples") == "total: 90");
    CHECK(shop.receipt("three apples") == "sorry: I did not understand that");
    CHECK(shop.receipt("2 melon") == "sorry: not enough left");
}
