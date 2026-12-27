// order_book: solution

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
        if (quantity == 0) return false;
        // try_emplace answers "is it there?" and inserts, with one lookup.
        if (!orders_.try_emplace(id, Order{side, price, quantity}).second) return false;
        with_levels(side, [&](auto& levels) {
            Total& level = levels[price];
            level.quantity += quantity;
            ++level.orders;
        });
        return true;
    }

    bool reduce(OrderId id, Quantity by) {
        const auto it = orders_.find(id);
        if (it == orders_.end()) return false;
        Order& order = it->second;
        // The level must lose what the ORDER really had, not `by`. Unsigned numbers
        // would wrap around to 4 billion otherwise.
        const bool gone = by >= order.quantity;
        const Quantity removed = gone ? order.quantity : by;
        with_levels(order.side, [&](auto& levels) {
            const auto level = levels.find(order.price);
            level->second.quantity -= removed;
            if (gone && --level->second.orders == 0) levels.erase(level);
        });
        order.quantity -= removed;
        if (gone) orders_.erase(it);
        return true;
    }

    bool cancel(OrderId id) {
        const auto it = orders_.find(id);
        return it != orders_.end() && reduce(id, it->second.quantity);
    }

    std::optional<Level> best(Side side) const {
        // Not depth(side, 1): that would allocate a vector for the hottest question.
        std::optional<Level> result;
        with_levels(side, [&](const auto& levels) {
            if (levels.empty()) return;
            const auto& [price, total] = *levels.begin();
            result = Level{price, total.quantity, total.orders};
        });
        return result;
    }

    std::vector<Level> depth(Side side, std::size_t n) const {
        std::vector<Level> result;
        with_levels(side, [&](const auto& levels) {
            for (const auto& [price, total] : levels) {
                if (result.size() == n) break;
                result.push_back({price, total.quantity, total.orders});
            }
        });
        return result;
    }

private:
    struct Order {
        Side side;
        Price price;
        Quantity quantity;
    };
    struct Total {
        std::uint64_t quantity = 0;
        std::uint32_t orders = 0;
    };

    // The two maps have different types, because they sort differently. This helper
    // hides that, so each rule above is written only once. ("Deducing
    // this" from C++23 would replace the pair of functions, but needs GCC 14.)
    template <class F>
    void with_levels(Side side, F f) {
        if (side == Side::buy) f(bids_);
        else f(asks_);
    }
    template <class F>
    void with_levels(Side side, F f) const {
        if (side == Side::buy) f(bids_);
        else f(asks_);
    }

    // With std::greater the best level is always begin(), on both sides.
    std::map<Price, Total, std::greater<>> bids_;
    std::map<Price, Total> asks_;
    std::unordered_map<OrderId, Order> orders_;

    // A map is clear and correct, but every level is somewhere else in memory. Nearly
    // all changes happen close to the best price, so fast books use a sorted vector
    // with the best price at its END (cheap to insert and erase there), or an array
    // with one entry per tick. Both have the same interface as this class.
};
