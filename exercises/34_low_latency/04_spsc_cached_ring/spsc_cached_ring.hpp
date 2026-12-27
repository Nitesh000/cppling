// spsc_cached_ring: The fastest way between two threads
//
// One thread receives market data, another one makes decisions. Between them is a
// ring buffer for a Single Producer and a Single Consumer:
//
//            head_ (consumer)      tail_ (producer)
//               v                     v
//     [   ][   ][ A ][ B ][ C ][ D ][   ][   ]       tail_ - head_ = 4 elements
//
// The queue below is correct. But look at what the processor has to do. Every core has
// its own cache, and memory moves between cores in lines of 64 bytes. If one core
// writes a line, the others lose their copy, and must fetch it again. This takes about
// 100 ns, longer than everything else in `push` together.
//
//   Problem 1: head_ and tail_ lie on the same line, so the two threads take it from
//              each other all the time, although neither writes the other's index.
//              This is FALSE SHARING.
//   Problem 2: each push reads head_, which the consumer has just changed. But the
//              producer doesn't need the newest value! If there was room for 500
//              elements a moment ago, there still is: the consumer only makes more.
//
// YOUR TASK: make the queue fast. The tests count.
//   - Put data of the producer and data of the consumer at least 64 bytes apart.
//   - Let each side keep its own copy of the OTHER index. Load the real one, with
//     memory_order_acquire, only if the copy says "full" or "empty".
//   - Keep the template parameter `Atomic`: the tests use it to count the loads.
//
// Check it:  ./cppling check spsc_cached_ring
// Stuck?     ./cppling hint spsc_cached_ring

#pragma once

#include <array>
#include <atomic>
#include <bit>
#include <cstddef>
#include <utility>

template <class T, std::size_t Capacity, template <class> class Atomic = std::atomic>
class SpscRing {
    static_assert(std::has_single_bit(Capacity), "the capacity must be a power of two");

public:
    // Only the producer thread may call this. false if the queue is full.
    bool push(T value) {
        const std::size_t tail = tail_.load(std::memory_order_relaxed);
        if (tail - head_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[tail & (Capacity - 1)] = std::move(value);
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }

    // Only the consumer thread may call this. false if the queue is empty.
    bool pop(T& out) {
        const std::size_t head = head_.load(std::memory_order_relaxed);
        if (head == tail_.load(std::memory_order_acquire)) return false;
        out = std::move(slots_[head & (Capacity - 1)]);
        head_.store(head + 1, std::memory_order_release);
        return true;
    }

private:
    Atomic<std::size_t> head_{0};  // the next to read, written by the consumer
    Atomic<std::size_t> tail_{0};  // the next to write, written by the producer
    std::array<T, Capacity> slots_{};
};
