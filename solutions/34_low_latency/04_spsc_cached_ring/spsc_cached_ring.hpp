// spsc_cached_ring: solution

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
        if (tail - head_copy_ == Capacity) {
            // The copy may be old, so ask once before giving up. In a queue that is
            // half full, this happens about once for hundreds of pushes.
            head_copy_ = head_.load(std::memory_order_acquire);
            if (tail - head_copy_ == Capacity) return false;
        }
        slots_[tail & (Capacity - 1)] = std::move(value);
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }

    // Only the consumer thread may call this. false if the queue is empty.
    bool pop(T& out) {
        const std::size_t head = head_.load(std::memory_order_relaxed);
        // An old copy of the tail is always too small, never too big. So we may think
        // "empty" too early, and then check, but never read an unfinished slot.
        if (head == tail_copy_) {
            tail_copy_ = tail_.load(std::memory_order_acquire);
            if (head == tail_copy_) return false;
        }
        out = std::move(slots_[head & (Capacity - 1)]);
        head_.store(head + 1, std::memory_order_release);
        return true;
    }

private:
    // Each side has a line with its index and its private copy of the other one. They
    // are used together, so they belong together. std::hardware_destructive_interference_size
    // is meant for this number, but it can change with compiler flags. Apple's chips
    // have lines of 128 bytes, and some projects always use 128.
    static constexpr std::size_t line = 64;

    alignas(line) Atomic<std::size_t> tail_{0};  // written by the producer
    std::size_t head_copy_ = 0;                  // only for the producer

    alignas(line) Atomic<std::size_t> head_{0};  // written by the consumer
    std::size_t tail_copy_ = 0;                  // only for the consumer

    alignas(line) std::array<T, Capacity> slots_{};
};
