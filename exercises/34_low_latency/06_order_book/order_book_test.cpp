#include "order_book.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <vector>

namespace {
void check_level(const std::optional<Level>& got, Level want) {
    REQUIRE_MESSAGE(got.has_value(), "there should be a level at price ", want.price);
    CHECK(got->price == want.price);
    CHECK(got->quantity == want.quantity);
    CHECK(got->orders == want.orders);
}
}  // namespace

TEST_CASE("an empty book has no best price") {
    const OrderBook book;
    CHECK_FALSE(book.best(Side::buy).has_value());
    CHECK_FALSE(book.best(Side::sell).has_value());
    CHECK(book.depth(Side::buy, 5).empty());
}

TEST_CASE("the best bid is the highest, the best ask the lowest") {
    OrderBook book;
    CHECK(book.add(1, Side::buy, 10'015, 150));
    CHECK(book.add(2, Side::buy, 10'020, 300));
    CHECK(book.add(3, Side::buy, 10'010, 900));
    CHECK(book.add(4, Side::sell, 10'030, 500));
    CHECK(book.add(5, Side::sell, 10'025, 100));
    check_level(book.best(Side::buy), {10'020, 300, 1});
    check_level(book.best(Side::sell), {10'025, 100, 1});
}

TEST_CASE("orders with the same price are added up") {
    OrderBook book;
    book.add(1, Side::buy, 100, 4'000'000'000);
    book.add(2, Side::buy, 100, 4'000'000'000);
    check_level(book.best(Side::buy), {100, 8'000'000'000, 2});
}

TEST_CASE("depth lists the levels from the best one on") {
    OrderBook book;
    OrderId id = 0;
    for (Price p : {3, 1, 2, 5, 4}) {
        book.add(++id, Side::buy, p, 10);
        book.add(++id, Side::sell, 10 + p, 20);
    }
    CHECK((book.depth(Side::buy, 3) == std::vector<Level>{{5, 10, 1}, {4, 10, 1}, {3, 10, 1}}));
    CHECK((book.depth(Side::sell, 2) == std::vector<Level>{{11, 20, 1}, {12, 20, 1}}));
    CHECK(book.depth(Side::sell, 100).size() == 5);
    CHECK(book.depth(Side::sell, 0).empty());
}

TEST_CASE("cancelling the last order removes the level") {
    OrderBook book;
    book.add(1, Side::sell, 100, 10);
    book.add(2, Side::sell, 100, 20);
    book.add(3, Side::sell, 101, 30);
    CHECK(book.cancel(1));
    check_level(book.best(Side::sell), {100, 20, 1});
    CHECK(book.cancel(2));
    check_level(book.best(Side::sell), {101, 30, 1});
    CHECK_FALSE_MESSAGE(book.cancel(2), "order 2 is gone already");
    CHECK(book.cancel(3));
    CHECK_FALSE(book.best(Side::sell).has_value());
}

TEST_CASE("orders can shrink") {
    OrderBook book;
    book.add(1, Side::buy, 100, 50);
    book.add(2, Side::buy, 100, 10);
    CHECK(book.reduce(1, 20));
    check_level(book.best(Side::buy), {100, 40, 2});
    CHECK(book.reduce(1, 30));
    check_level(book.best(Side::buy), {100, 10, 1});
    CHECK_FALSE(book.reduce(1, 1));
    CHECK_FALSE(book.reduce(77, 1));
}

TEST_CASE("reducing by too much only takes what the order had") {
    OrderBook book;
    book.add(1, Side::buy, 100, 50);
    book.add(2, Side::buy, 100, 10);
    CHECK(book.reduce(2, 4'000'000'000));
    check_level(book.best(Side::buy), {100, 50, 1});
}

TEST_CASE("bad orders change nothing") {
    OrderBook book;
    CHECK(book.add(1, Side::buy, 100, 50));
    CHECK_FALSE_MESSAGE(book.add(1, Side::sell, 200, 5), "the id 1 is in use");
    CHECK_FALSE_MESSAGE(book.add(2, Side::buy, 100, 0), "an order for nothing");
    check_level(book.best(Side::buy), {100, 50, 1});
    CHECK_FALSE(book.best(Side::sell).has_value());
    CHECK_FALSE(book.cancel(2));
    CHECK(book.cancel(1));
    CHECK_MESSAGE(book.add(1, Side::sell, 200, 5), "after the cancel the id is free again");
}

TEST_CASE("after many changes the totals are still right") {
    struct Simple {
        OrderId id;
        Side side;
        Price price;
        Quantity quantity;
    };
    std::mt19937 rng(9);
    OrderBook book;
    std::vector<Simple> all;
    for (OrderId id = 1; id <= 5'000; ++id) {
        if (rng() % 3 != 0 || all.empty()) {
            const Simple o{id, rng() % 2 ? Side::buy : Side::sell, static_cast<Price>(rng() % 20),
                           static_cast<Quantity>(1 + rng() % 100)};
            all.push_back(o);
            REQUIRE(book.add(o.id, o.side, o.price, o.quantity));
        } else {
            const std::size_t i = rng() % all.size();
            const Quantity by = 1 + rng() % 100;
            REQUIRE(book.reduce(all[i].id, by));
            if (by >= all[i].quantity) all.erase(all.begin() + static_cast<std::ptrdiff_t>(i));
            else all[i].quantity -= by;
        }
    }
    for (Side side : {Side::buy, Side::sell}) {
        std::vector<Level> expected;
        for (Price i = 0; i < 20; ++i) {
            const Price price = side == Side::buy ? 19 - i : i;
            Level level{price, 0, 0};
            for (const auto& o : all) {
                if (o.side != side || o.price != price) continue;
                level.quantity += o.quantity;
                ++level.orders;
            }
            if (level.orders > 0) expected.push_back(level);
        }
        CHECK((book.depth(side, 100) == expected));
    }
}
