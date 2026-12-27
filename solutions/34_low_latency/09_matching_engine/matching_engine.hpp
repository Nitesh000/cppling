// matching_engine: solution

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
        if (order.quantity == 0 || by_id_.contains(order.id)) return {};
        // The two sides of the book are maps with different types. Choose them once,
        // here, and everything below is written only once for both directions.
        return order.side == Side::buy ? match(order, asks_, bids_) : match(order, bids_, asks_);
    }

    // false if no order with this id waits in the book.
    bool cancel(OrderId id) {
        const auto it = by_id_.find(id);
        if (it == by_id_.end()) return false;
        const Place place = it->second;
        by_id_.erase(it);
        const auto remove_from = [&](auto& side) {
            const auto level = side.find(place.price);
            level->second.erase(place.order);
            if (level->second.empty()) side.erase(level);
        };
        if (place.side == Side::buy) remove_from(bids_);
        else remove_from(asks_);
        return true;
    }

    Result replace(OrderId id, Price price, Quantity quantity) {
        const auto it = by_id_.find(id);
        if (it == by_id_.end() || quantity == 0) return {};
        const Place place = it->second;
        if (price == place.price && quantity <= place.order->quantity) {
            // Asking for less hurts nobody behind you, so you may keep your place.
            // Asking for more would let people queue with a tiny order and grow later.
            place.order->quantity = quantity;
            return {true, {}, quantity};
        }
        cancel(id);
        return submit({id, place.side, Type::limit, price, quantity});
    }

    // The best price on this side, and the quantity of all orders that wait there.
    std::optional<std::pair<Price, std::uint64_t>> best(Side side) const {
        const auto top = [](const auto& levels) -> std::optional<std::pair<Price, std::uint64_t>> {
            if (levels.empty()) return std::nullopt;
            const auto& [price, queue] = *levels.begin();
            std::uint64_t total = 0;
            for (const auto& waiting : queue) total += waiting.quantity;
            return std::pair{price, total};
        };
        return side == Side::buy ? top(bids_) : top(asks_);
    }

private:
    struct Waiting {
        OrderId id;
        Quantity quantity;
    };
    using Queue = std::list<Waiting>;  // the oldest at the front

    struct Place {
        Side side;
        Price price;
        Queue::iterator order;  // a list never moves its elements, so this stays valid
    };

    template <class Opposite, class Own>
    Result match(const NewOrder& order, Opposite& opposite, Own& own) {
        // The map's own comparison knows what "better" means on that side. A level at
        // price p suits us if our limit is not better than p in ITS order:
        //   asks sort by <, a buy at 100 takes p if !(100 < p)
        //   bids sort by >, a sell at 100 takes p if !(100 > p)
        const auto suits = [&](Price p) {
            return order.type == Type::market || !opposite.key_comp()(order.price, p);
        };

        if (order.type == Type::fok) {
            // Count first, trade later. Trading first and undoing it would be much
            // harder, and other people would have seen the trades already.
            std::uint64_t available = 0;
            for (auto it = opposite.begin(); it != opposite.end() && suits(it->first); ++it) {
                for (const auto& maker : it->second) available += maker.quantity;
                if (available >= order.quantity) break;
            }
            if (available < order.quantity) return {true, {}, 0};
        }

        Result result{true, {}, 0};
        Quantity left = order.quantity;
        while (left > 0 && !opposite.empty() && suits(opposite.begin()->first)) {
            const auto level = opposite.begin();
            Waiting& maker = level->second.front();
            const Quantity traded = std::min(left, maker.quantity);
            result.trades.push_back({maker.id, order.id, level->first, traded});
            left -= traded;
            maker.quantity -= traded;
            if (maker.quantity == 0) {
                by_id_.erase(maker.id);
                level->second.pop_front();
                if (level->second.empty()) opposite.erase(level);
            }
        }

        if (left > 0 && order.type == Type::limit) {
            Queue& queue = own[order.price];
            queue.push_back({order.id, left});
            by_id_[order.id] = Place{order.side, order.price, std::prev(queue.end())};
            result.resting = left;
        }
        return result;
    }

    std::map<Price, Queue, std::greater<>> bids_;  // both sides: the best level first
    std::map<Price, Queue> asks_;
    std::unordered_map<OrderId, Place> by_id_;

    // This version is easy to read and to trust. To make it fast, keep the tests and
    // change what is behind it: the queues become an intrusive list in a pool, the maps
    // an array indexed by the tick, and trades go to a callback instead of a vector. One
    // thread per stock needs no locks at all: an SPSC ring brings the orders in, another
    // one takes the trades out.
};
