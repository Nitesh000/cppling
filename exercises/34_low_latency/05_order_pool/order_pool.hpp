// order_pool: No memory requests on the hot path
//
// The code that runs for every message is called the HOT PATH. `new` has no place
// there. It is usually quick, but sometimes it needs a lock, or asks the operating
// system, and then one order waits 1000 times longer than the others. Trading systems
// get all their memory in the morning and don't ask again until the evening.
//
// The typical building block is a POOL: an array of nodes, made once. Nodes that are
// not in use form a chain, the FREE LIST. The nodes in use form another chain, the
// queue. Links are indexes into the array:
//
//     nodes     0     1     2     3     4
//               C     -     A     B     -
//     queue     2 -> 3 -> 0                 (first to last)
//     free      1 -> 4
//
// Links in both directions, stored inside the nodes themselves, let you take any node
// out in a few steps, without searching. Such a list is called INTRUSIVE.
//
// `OrderQueue` holds the orders that wait at one price: first come, first served. Most
// orders are cancelled before they are ever filled, so `cancel` must be fast too.
//
// YOUR TASK: rewrite the inside. The behaviour stays the same.
//   - Memory may only be allocated in the constructor. `push`, `pop` and `cancel`
//     never allocate and contain no loops.
//   - A Handle for an order that is gone must be refused, even if its place is in use
//     again. You may choose what the two numbers in it mean.
//
// Check it:  ./cppling check order_pool
// Stuck?     ./cppling hint order_pool

#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <list>
#include <map>
#include <optional>

struct Order {
    std::uint64_t id = 0;
    std::uint32_t quantity = 0;
    bool operator==(const Order&) const = default;
};

struct Handle {
    std::uint32_t slot = 0;
    std::uint32_t generation = 0;
};

class OrderQueue {
public:
    explicit OrderQueue(std::uint32_t capacity) : capacity_(capacity) {}

    // nullopt if the queue is full.
    std::optional<Handle> push(const Order& order) {
        if (orders_.size() == capacity_) return std::nullopt;
        orders_.push_back(order);
        const std::uint32_t number = next_number_++;
        by_number_[number] = std::prev(orders_.end());
        return Handle{number, 0};
    }

    // Removes and returns the oldest order.
    std::optional<Order> pop() {
        if (orders_.empty()) return std::nullopt;
        const Order order = orders_.front();
        by_number_.erase(by_number_.begin());
        orders_.pop_front();
        return order;
    }

    // Removes this order, wherever it is. false if it is gone already.
    bool cancel(Handle h) {
        const auto it = by_number_.find(h.slot);
        if (it == by_number_.end()) return false;
        orders_.erase(it->second);
        by_number_.erase(it);
        return true;
    }

    std::size_t size() const { return orders_.size(); }

private:
    std::size_t capacity_;
    std::list<Order> orders_;
    std::map<std::uint32_t, std::list<Order>::iterator> by_number_;
    std::uint32_t next_number_ = 0;
};
