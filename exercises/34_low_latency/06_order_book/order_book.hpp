// order_book: Who wants to buy, and for how much?
//
// The heart of every exchange is the ORDER BOOK. It holds the orders that found no
// partner yet. BIDS want to buy, ASKS want to sell:
//
//          bids (buy)        asks (sell)
//        qty    price       price    qty
//        300    100.20      100.25   100      <- best bid and best ask
//        150    100.15      100.30   500
//        900    100.10      100.40    50
//
// All orders with the same price form a LEVEL. The best bid is the HIGHEST, the best ask
// the LOWEST price. The gap between them is called the SPREAD.
//
// Traders receive the changes as a stream and build their own copy of the book. The
// question asked most often is "what is the best price?", so it must be quick.
//
// YOUR TASK: complete `OrderBook`.
//   - `add` returns false for an id that is in the book already or a quantity of 0.
//   - `reduce` takes away part of the quantity of an order (a partial cancel or a
//     trade). An order that reaches 0 or less leaves the book. false for an unknown id.
//   - `cancel` removes an order. false for an unknown id.
//   - A level without orders must disappear.
//   - `best(side)` is the best level or nullopt, in constant time. `depth(side, n)`
//     gives up to n levels, the best one first.
// Orders on different sides are not matched here, that comes at the end of the chapter.
//
// Check it:  ./cppling check order_book
// Stuck?     ./cppling hint order_book

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

using Price = std::int64_t;
using OrderId = std::uint64_t;
using Quantity = std::uint32_t;

enum class Side { buy, sell };

struct Level {
    Price price = 0;
    std::uint64_t quantity = 0;  // of all orders at this price together
    std::uint32_t orders = 0;    // how many orders these are
    bool operator==(const Level&) const = default;
};

class OrderBook {
public:
    bool add(OrderId id, Side side, Price price, Quantity quantity) {
        (void)id, (void)side, (void)price, (void)quantity;
        return false;  // TODO
    }

    bool reduce(OrderId id, Quantity by) {
        (void)id, (void)by;
        return false;  // TODO
    }

    bool cancel(OrderId id) {
        (void)id;
        return false;  // TODO
    }

    std::optional<Level> best(Side side) const {
        (void)side;
        return std::nullopt;  // TODO
    }

    std::vector<Level> depth(Side side, std::size_t n) const {
        (void)side, (void)n;
        return {};  // TODO
    }

private:
    // TODO: which containers make these operations quick? Think about how the prices
    // are sorted on each side.
};
