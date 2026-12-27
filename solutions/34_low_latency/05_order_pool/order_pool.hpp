// order_pool: solution

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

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
    explicit OrderQueue(std::uint32_t capacity) : nodes_(capacity) {
        // At the beginning all nodes are free, in one long chain. Writing to all of
        // them has a welcome side effect: the system really hands out the memory now,
        // and not at the first order.
        for (std::uint32_t i = 0; i < capacity; ++i) nodes_[i].next = i + 1 < capacity ? i + 1 : none;
        free_ = capacity > 0 ? 0 : none;
    }

    // nullopt if the queue is full.
    std::optional<Handle> push(const Order& order) noexcept {
        if (free_ == none) return std::nullopt;
        const std::uint32_t slot = free_;
        Node& node = nodes_[slot];
        free_ = node.next;

        node.order = order;
        node.previous = last_;
        node.next = none;
        node.in_use = true;
        (last_ == none ? first_ : nodes_[last_].next) = slot;
        last_ = slot;
        ++size_;
        return Handle{slot, node.generation};
    }

    // Removes and returns the oldest order.
    std::optional<Order> pop() noexcept {
        if (first_ == none) return std::nullopt;
        const Order order = nodes_[first_].order;
        release(first_);
        return order;
    }

    // Removes this order, wherever it is. false if it is gone already.
    bool cancel(Handle h) noexcept {
        if (h.slot >= nodes_.size()) return false;
        const Node& node = nodes_[h.slot];
        // The generation goes up each time a node is released. An old handle then no
        // longer matches, although the slot may hold another order by now. Without
        // this, you would cancel the order of a stranger (the "ABA problem").
        if (!node.in_use || node.generation != h.generation) return false;
        release(h.slot);
        return true;
    }

    std::size_t size() const noexcept { return size_; }

private:
    static constexpr std::uint32_t none = 0xFFFFFFFF;

    // Indexes instead of pointers: half the size, and they stay right if the whole
    // array is copied, for example into a snapshot.
    struct Node {
        Order order;
        std::uint32_t previous = none;
        std::uint32_t next = none;  // the next in the queue, or in the free list
        std::uint32_t generation = 0;
        bool in_use = false;
    };

    void release(std::uint32_t slot) noexcept {
        Node& node = nodes_[slot];
        (node.previous == none ? first_ : nodes_[node.previous].next) = node.next;
        (node.next == none ? last_ : nodes_[node.next].previous) = node.previous;

        node.in_use = false;
        ++node.generation;
        // Put it at the FRONT of the free list. The node used last is most likely
        // still in the cache.
        node.next = free_;
        free_ = slot;
        --size_;
    }

    std::vector<Node> nodes_;  // never grows
    std::uint32_t free_ = none;
    std::uint32_t first_ = none;
    std::uint32_t last_ = none;
    std::size_t size_ = 0;
};
