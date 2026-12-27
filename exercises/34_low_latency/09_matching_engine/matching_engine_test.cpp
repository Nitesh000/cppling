#include "matching_engine.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace {
NewOrder buy(OrderId id, Price price, Quantity quantity, Type type = Type::limit) {
    return {id, Side::buy, type, price, quantity};
}
NewOrder sell(OrderId id, Price price, Quantity quantity, Type type = Type::limit) {
    return {id, Side::sell, type, price, quantity};
}
// "taker x maker: quantity @ price", readable in messages
std::string text(const std::vector<Trade>& trades) {
    std::string s;
    for (const auto& t : trades)
        s += std::to_string(t.taker) + "x" + std::to_string(t.maker) + ":" + std::to_string(t.quantity) + "@" +
             std::to_string(t.price) + " ";
    return s;
}
std::string best(const MatchingEngine& e, Side side) {
    const auto b = e.best(side);
    return b ? std::to_string(b->second) + "@" + std::to_string(b->first) : "nothing";
}
}  // namespace

// ---- Part 1 ----

TEST_CASE("part 1: orders that don't meet wait in the book") {
    MatchingEngine e;
    const auto r = e.submit(buy(1, 99, 10));
    CHECK(r.accepted);
    CHECK(r.trades.empty());
    CHECK(r.resting == 10);
    e.submit(sell(2, 101, 20));
    e.submit(buy(3, 98, 30));
    e.submit(sell(4, 101, 5));
    CHECK(best(e, Side::buy) == "10@99");
    CHECK(best(e, Side::sell) == "25@101");
}

TEST_CASE("part 1: the best price comes first, then the oldest order") {
    MatchingEngine e;
    e.submit(sell(4, 10'030, 200));
    e.submit(sell(7, 10'025, 100));
    e.submit(sell(9, 10'025, 50));
    const auto r = e.submit(buy(20, 10'030, 120));
    CHECK_MESSAGE(text(r.trades) == "20x7:100@10025 20x9:20@10025 ", "written as taker x maker : quantity @ price");
    CHECK(r.resting == 0);
    CHECK(best(e, Side::sell) == "30@10025");
    CHECK(best(e, Side::buy) == "nothing");
}

TEST_CASE("part 1: selling works the same way round") {
    MatchingEngine e;
    e.submit(buy(1, 98, 10));
    e.submit(buy(2, 100, 10));
    e.submit(buy(3, 99, 10));
    const auto r = e.submit(sell(4, 99, 25));
    CHECK(text(r.trades) == "4x2:10@100 4x3:10@99 ");
    CHECK_MESSAGE(r.resting == 5, "98 is too little for the seller, so 5 wait");
    CHECK(best(e, Side::sell) == "5@99");
    CHECK(best(e, Side::buy) == "10@98");
}

TEST_CASE("part 1: an equal price is a match") {
    MatchingEngine e;
    e.submit(sell(1, 100, 5));
    CHECK(text(e.submit(buy(2, 100, 5)).trades) == "2x1:5@100 ");
    CHECK(best(e, Side::sell) == "nothing");
    CHECK(best(e, Side::buy) == "nothing");
}

TEST_CASE("part 1: a maker that was filled in part keeps its place") {
    MatchingEngine e;
    e.submit(sell(1, 100, 10));
    e.submit(sell(2, 100, 10));
    e.submit(buy(3, 100, 4));
    CHECK(text(e.submit(buy(4, 100, 8)).trades) == "4x1:6@100 4x2:2@100 ");
}

// ---- Part 2 ----

TEST_CASE("part 2: a market order takes any price and never waits") {
    MatchingEngine e;
    e.submit(sell(1, 100, 10));
    e.submit(sell(2, 5'000, 10));
    const auto r = e.submit(buy(3, 0, 50, Type::market));
    CHECK(text(r.trades) == "3x1:10@100 3x2:10@5000 ");
    CHECK(r.resting == 0);
    CHECK(best(e, Side::buy) == "nothing");
    e.submit(buy(4, 7, 10));
    CHECK(text(e.submit(sell(5, 999, 3, Type::market)).trades) == "5x4:3@7 ");
}

TEST_CASE("part 2: immediate-or-cancel respects its limit and never waits") {
    MatchingEngine e;
    e.submit(sell(1, 100, 10));
    e.submit(sell(2, 101, 10));
    const auto r = e.submit(buy(3, 100, 15, Type::ioc));
    CHECK(text(r.trades) == "3x1:10@100 ");
    CHECK(r.resting == 0);
    CHECK(best(e, Side::buy) == "nothing");
    CHECK(best(e, Side::sell) == "10@101");
    CHECK_FALSE_MESSAGE(e.cancel(3), "order 3 is not in the book");
}

TEST_CASE("part 2: fill-or-kill trades everything or nothing") {
    MatchingEngine e;
    e.submit(sell(1, 100, 10));
    e.submit(sell(2, 101, 10));
    e.submit(sell(3, 102, 10));
    const auto killed = e.submit(buy(4, 101, 21, Type::fok));
    CHECK_MESSAGE(killed.accepted, "the order was fine, there just was not enough");
    CHECK(killed.trades.empty());
    CHECK(killed.resting == 0);
    CHECK_MESSAGE(best(e, Side::sell) == "10@100", "a killed order must not change the book");
    CHECK(text(e.submit(buy(5, 101, 20, Type::fok)).trades) == "5x1:10@100 5x2:10@101 ");
    e.submit(buy(6, 90, 5));
    CHECK(text(e.submit(sell(7, 90, 5, Type::fok)).trades) == "7x6:5@90 ");
}

// ---- Part 3 ----

TEST_CASE("part 3: a cancelled order doesn't trade") {
    MatchingEngine e;
    e.submit(sell(1, 100, 10));
    e.submit(sell(2, 100, 10));
    e.submit(sell(3, 101, 10));
    CHECK(e.cancel(1));
    CHECK_FALSE(e.cancel(1));
    CHECK(text(e.submit(buy(4, 100, 5)).trades) == "4x2:5@100 ");
    CHECK(e.cancel(2));
    CHECK(best(e, Side::sell) == "10@101");
}

TEST_CASE("part 3: orders that were filled can't be cancelled") {
    MatchingEngine e;
    e.submit(sell(1, 100, 10));
    e.submit(buy(2, 100, 10));
    CHECK_FALSE(e.cancel(1));
    CHECK_FALSE(e.cancel(2));
}

TEST_CASE("part 3: asking for less keeps the place in the queue") {
    MatchingEngine e;
    e.submit(buy(1, 100, 10));
    e.submit(buy(2, 100, 10));
    const auto r = e.replace(1, 100, 4);
    CHECK(r.accepted);
    CHECK(r.resting == 4);
    CHECK(text(e.submit(sell(3, 100, 6)).trades) == "3x1:4@100 3x2:2@100 ");
}

TEST_CASE("part 3: asking for more goes to the end of the queue") {
    MatchingEngine e;
    e.submit(buy(1, 100, 10));
    e.submit(buy(2, 100, 10));
    CHECK(e.replace(1, 100, 11).resting == 11);
    CHECK(text(e.submit(sell(3, 100, 12)).trades) == "3x2:10@100 3x1:2@100 ");
}

TEST_CASE("part 3: a new price can trade at once") {
    MatchingEngine e;
    e.submit(buy(1, 100, 10));
    e.submit(sell(2, 105, 4));
    const auto r = e.replace(1, 105, 10);
    CHECK(r.accepted);
    CHECK(text(r.trades) == "1x2:4@105 ");
    CHECK(r.resting == 6);
    CHECK(best(e, Side::buy) == "6@105");
}

// ---- Part 4 ----

TEST_CASE("part 4: bad requests are refused and change nothing") {
    MatchingEngine e;
    CHECK(e.submit(sell(1, 100, 10)).accepted);
    CHECK_FALSE(e.submit(buy(2, 100, 0)).accepted);
    const auto twice = e.submit(buy(1, 100, 5));
    CHECK_FALSE_MESSAGE(twice.accepted, "order 1 is still in the book");
    CHECK(twice.trades.empty());
    CHECK_FALSE(e.replace(99, 100, 5).accepted);
    CHECK_FALSE(e.replace(1, 100, 0).accepted);
    CHECK(best(e, Side::sell) == "10@100");
}

TEST_CASE("part 4: an id is free again when its order has left the book") {
    MatchingEngine e;
    e.submit(sell(1, 100, 10));
    e.submit(buy(2, 100, 10));
    CHECK(e.submit(sell(1, 100, 3)).accepted);
    CHECK(e.submit(buy(2, 90, 3)).accepted);
}

TEST_CASE("part 4: a random trading day keeps all promises") {
    std::mt19937 rng(11);
    MatchingEngine e;
    std::uint64_t submitted = 0, traded = 0, removed = 0;
    std::vector<std::pair<OrderId, Quantity>> open;  // what we believe is in the book
    for (OrderId id = 1; id <= 20'000; ++id) {
        if (rng() % 3 == 0 && !open.empty()) {
            const std::size_t i = rng() % open.size();
            REQUIRE(e.cancel(open[i].first));
            removed += open[i].second;
            open.erase(open.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        const Quantity quantity = 1 + rng() % 50;
        const Price price = 90 + static_cast<Price>(rng() % 21);
        const bool is_buy = rng() % 2 == 0;
        const auto r = e.submit(is_buy ? buy(id, price, quantity) : sell(id, price, quantity));
        REQUIRE(r.accepted);
        submitted += quantity;
        Quantity filled = 0;
        for (const auto& t : r.trades) {
            REQUIRE_MESSAGE((is_buy ? t.price <= price : t.price >= price), "nobody gets a worse price than their limit");
            const auto maker =
                std::find_if(open.begin(), open.end(), [&](const auto& o) { return o.first == t.maker; });
            REQUIRE(maker != open.end());
            REQUIRE(maker->second >= t.quantity);
            maker->second -= t.quantity;
            if (maker->second == 0) open.erase(maker);
            filled += t.quantity;
        }
        REQUIRE(filled + r.resting == quantity);
        traded += filled;
        if (r.resting > 0) open.emplace_back(id, r.resting);
        const auto bid = e.best(Side::buy);
        const auto ask = e.best(Side::sell);
        if (bid && ask) REQUIRE_MESSAGE(bid->first < ask->first, "these two should have traded");
    }
    std::uint64_t waiting = 0;
    for (const auto& [id, quantity] : open) waiting += quantity;
    CHECK_MESSAGE(submitted == 2 * traded + removed + waiting, "no share may appear or disappear");
}
