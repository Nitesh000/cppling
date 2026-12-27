// spsc_queue: solution

#pragma once

#include <atomic>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

template <class T>
class SpscQueue {
public:
    explicit SpscQueue(std::size_t capacity) : slots_(capacity) {}

    // Called by the producer only. Returns false if the queue is full, and leaves `value` untouched then.
    bool try_push(T&& value) {
        const auto tail = tail_.load(std::memory_order_relaxed);  // our own variable
        // Acquire pairs with the release in try_pop: when we see that the slot is free, the consumer has really finished
        // moving the old value out of it.
        if (tail - head_.load(std::memory_order_acquire) == slots_.size()) return false;
        slots_[tail % slots_.size()] = std::move(value);
        tail_.store(tail + 1, std::memory_order_release);  // first the content, then the announcement
        return true;
    }

    // Called by the consumer only. Returns nothing if the queue is empty.
    std::optional<T> try_pop() {
        const auto head = head_.load(std::memory_order_relaxed);
        if (head == tail_.load(std::memory_order_acquire)) return std::nullopt;
        std::optional<T> value(std::move(slots_[head % slots_.size()]));
        head_.store(head + 1, std::memory_order_release);
        return value;
    }

private:
    std::vector<T> slots_;
    // On different cache lines, so that the two threads don't slow each other down. The performance chapter has more on this.
    alignas(64) std::atomic<std::size_t> head_ = 0;
    alignas(64) std::atomic<std::size_t> tail_ = 0;

    // Two improvements from real implementations: a capacity that is a power of two, so that `% capacity` becomes a fast
    // `& (capacity - 1)`, and a private copy of the other side's position, which is refreshed only when the queue looks full
    // or empty. The low-latency chapter comes back to that.
};
