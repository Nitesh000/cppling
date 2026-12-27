// matching_engine: Checkpoint: your own stock exchange
//
// The MATCHING ENGINE is the program inside an exchange that brings buyers and sellers
// together. The rule is PRICE-TIME PRIORITY: the best price first, and among equal
// prices the order that came first.
//
//     asks:  100.25 [ #7: 100 ] [ #9: 50 ]     a new buy of 120 at 100.30 comes in:
//            100.30 [ #4: 200 ]                  100 with #7 at 100.25
//                                                 20 with #9 at 100.25
//
// The new order is the TAKER, the ones that wait in the book are MAKERS. A trade always
// happens at the price of the maker, so the taker often gets a better price than asked.
//
// Everything is deterministic: the same input always gives the same trades. So a second
// machine can run the same engine and take over at any time, and each trading day can be
// replayed.
//
// YOUR TASK, part by part:
//   Part 1, `submit` with a limit order (Type::limit): match it, as long as there are
//     quantity and prices that suit. What is left waits in the book. The result has the
//     trades in their order, and `resting`, the quantity that now waits.
//   Part 2, the other types: `market` takes any price. `ioc` ("immediate or cancel") has
//     a price limit. For both, what is left is thrown away. `fok` ("fill or kill") trades
//     completely or not at all.
//   Part 3, `cancel` and `replace`. A replace with the same price and a smaller quantity
//     keeps its place in the queue. All other changes are like a cancel and a new limit
//     order, which may trade at once. The new quantity is what should be left in the
//     book now.
//   Part 4, checks and speed. `submit` answers accepted = false, and does nothing, for
//     a quantity of 0 or the id of an order that waits in the book. `replace` does the
//     same for an unknown id or a quantity of 0. Finding an order by its id must not
//     search the book.
//
// Check it:  ./cppling check matching_engine
// Stuck?     ./cppling hint matching_engine

#pragma once

#include <algorithm>
#include <cstdint>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

using Price = std::int64_t;
using OrderId = std::uint64_t;
using Quantity = std::uint32_t;

enum class Side { buy, sell };
enum class Type { limit, market, ioc, fok };

struct NewOrder {
    OrderId id = 0;
    Side side = Side::buy;
    Type type = Type::limit;
    Price price = 0;  // not used for market orders
    Quantity quantity = 0;
};

struct Trade {
    OrderId maker = 0;
    OrderId taker = 0;
    Price price = 0;
    Quantity quantity = 0;
    bool operator==(const Trade&) const = default;
};

struct Result {
    bool accepted = false;
    std::vector<Trade> trades;
    Quantity resting = 0;
};

class MatchingEngine {
public:
    Result submit(const NewOrder& order) {
        (void)order;
        return {};  // TODO
    }

    // false if no order with this id waits in the book.
    bool cancel(OrderId id) {
        (void)id;
        return false;  // TODO
    }

    Result replace(OrderId id, Price price, Quantity quantity) {
        (void)id, (void)price, (void)quantity;
        return {};  // TODO
    }

    // The best price on this side, and the quantity of all orders that wait there.
    std::optional<std::pair<Price, std::uint64_t>> best(Side side) const {
        (void)side;
        return std::nullopt;  // TODO
    }

private:
    // TODO
};
