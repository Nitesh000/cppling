// aba_stack: solution

#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

class IndexStack {
public:
    // For the numbers 0 to capacity - 1. Starts empty.
    explicit IndexStack(std::uint32_t capacity) : next_(capacity) {}

    // Only for a number that isn't in the stack.
    void push(std::uint32_t index) {
        std::uint64_t head = head_.load(std::memory_order_relaxed);
        do {
            next_[index].store(index_of(head), std::memory_order_relaxed);
        } while (!head_.compare_exchange_weak(head, with_new_version(head, index), std::memory_order_release,
                                              std::memory_order_relaxed));
    }

    std::optional<std::uint32_t> pop() {
        std::uint64_t head = head_.load(std::memory_order_acquire);
        while (index_of(head) != none) {
            // Another thread may own this block already, and `next` may be nonsense. That is all right: then the version has
            // changed too, the CAS fails, and we never use it. But next_ has to be atomic, or reading it is a data race.
            std::uint32_t next = next_[index_of(head)].load(std::memory_order_relaxed);
            if (before_swap) before_swap();
            if (head_.compare_exchange_weak(head, with_new_version(head, next), std::memory_order_acquire, std::memory_order_acquire))
                return index_of(head);
        }
        return std::nullopt;
    }

    std::function<void()> before_swap;  // for tests

private:
    static constexpr std::uint32_t none = 0xffff'ffff;

    static std::uint32_t index_of(std::uint64_t head) { return static_cast<std::uint32_t>(head); }
    static std::uint64_t with_new_version(std::uint64_t old_head, std::uint32_t index) {
        std::uint64_t version = (old_head >> 32) + 1;  // starts again at 0 after 4 billion operations
        return version << 32 | index;
    }

    std::vector<std::atomic<std::uint32_t>> next_;
    std::atomic<std::uint64_t> head_ = none;  // version 0 in the upper half

    // For the bug to come back, a thread would have to sleep for exactly 2^32 operations. Most people can live with that.
    //
    // With real pointers instead of numbers it gets harder. There is no room for a version (some processors have a 128-bit CAS
    // for this), and worse, another thread may have deleted the node that we are about to read. The answers to that are called
    // hazard pointers and RCU, both part of C++26. Until then: use a well-tested library, or a mutex.
};
