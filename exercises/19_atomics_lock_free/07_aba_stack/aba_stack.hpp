// aba_stack: Bug hunt: it looks the same, but it isn't
//
// A memory pool has numbered blocks. A lock-free stack holds the numbers of the free ones: head_ is the top one, and
// next_[i] is the one below i.
//
//     head_ -> 0 -> 1 -> 2 -> none
//
// To pop, a thread reads head_ (0) and next_[0] (1), and then says: "if head_ is still 0, make it 1". It looks safe: if
// somebody else has been here, head_ is different, and the CAS fails. Now imagine that our thread is paused right before the
// CAS, and meanwhile another thread works:
//
//     pop -> 0       head_ -> 1 -> 2
//     pop -> 1       head_ -> 2
//     push 0         head_ -> 0 -> 2
//
// Our thread wakes up. head_ is 0, as before. But everything behind it has changed. This is the ABA problem: A became B and then
// A again, and a CAS can't see it. The result is a block that has two owners.
//
// The classic cure is a version number that is stored together with the value, and changes with every operation. Both have to
// be compared in one step, so pack two 32-bit numbers into one 64-bit atomic:
//
//     std::uint64_t both = (std::uint64_t{version} << 32) | index;
//
// YOUR TASK: repair the stack. The tests use before_swap to act exactly at the dangerous moment. Keep that call where it
// is: in pop, between reading next_ and the CAS.
//
// Check it:  ./cppling check aba_stack
// Stuck?     ./cppling hint aba_stack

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
        std::uint32_t head = head_.load(std::memory_order_relaxed);
        do {
            next_[index].store(head, std::memory_order_relaxed);
        } while (!head_.compare_exchange_weak(head, index, std::memory_order_release, std::memory_order_relaxed));
    }

    std::optional<std::uint32_t> pop() {
        std::uint32_t head = head_.load(std::memory_order_acquire);
        while (head != none) {
            std::uint32_t next = next_[head].load(std::memory_order_relaxed);
            if (before_swap) before_swap();
            if (head_.compare_exchange_weak(head, next, std::memory_order_acquire, std::memory_order_acquire)) return head;
        }
        return std::nullopt;
    }

    std::function<void()> before_swap;  // for tests

private:
    static constexpr std::uint32_t none = 0xffff'ffff;

    std::vector<std::atomic<std::uint32_t>> next_;
    std::atomic<std::uint32_t> head_ = none;
};
