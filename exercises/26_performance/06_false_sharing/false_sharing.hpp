// false_sharing: Neighbours that slow each other down
//
// Each CPU core has its own cache, and only one core at a time may write to a cache line (64 bytes). Before core B can
// write, it must take the line away from core A. This handover takes about 100 times longer than an addition.
//
// It happens even if the two cores write to DIFFERENT variables, as long as these lie in the same line. Nothing is
// shared in your program, and yet the hardware must share. This is called false sharing:
//
//     one line:   [ counter 0 ][ counter 1 ][ counter 2 ][ counter 3 ] ...
//                   ^ core A     ^ core B     ^ core C       all of them fight for the line
//
// The program is correct, no tool reports an error, but with 8 threads it may be slower than with one. The remedy is
// distance. `alignas(64)` puts a type at the beginning of a line and rounds its size up to a multiple of 64:
//
//     struct alignas(64) Seat { int guest; };      // sizeof(Seat) == 64
//
// YOUR TASK: the memory layout costs speed in two places. Repair both, without changing the interfaces.
//   1. ShardedCounter gives each thread a counter of its own, a "shard". Two shards must never share a cache line.
//   2. In QueueState, two threads work at the same time. The producer writes `tail` and `cached_head`, the consumer
//      writes `head` and `cached_tail`. What one thread writes must not share a line with what the other one writes.
//      What belongs to the same thread should stay together in one line.
//
// Check it:  ./cppling check false_sharing
// Stuck?     ./cppling hint false_sharing

#pragma once

#include <atomic>
#include <cstddef>
#include <vector>

inline constexpr std::size_t cache_line = 64;

class ShardedCounter {
public:
    explicit ShardedCounter(std::size_t shards) : shards_(shards) {}

    // Each thread uses its own shard, so there is no contention.
    void add(std::size_t shard, long n) { shards_[shard].fetch_add(n, std::memory_order_relaxed); }

    long total() const {
        long sum = 0;
        for (const auto& s : shards_) sum += s.load(std::memory_order_relaxed);
        return sum;
    }

    // Where the counter lives, for the tests.
    const void* address(std::size_t shard) const { return &shards_[shard]; }

private:
    std::vector<std::atomic<long>> shards_;
};

struct QueueState {
    std::atomic<std::size_t> head{0};  // written by the consumer
    std::atomic<std::size_t> tail{0};  // written by the producer
    std::size_t cached_head = 0;       // used only by the producer
    std::size_t cached_tail = 0;       // used only by the consumer
};
