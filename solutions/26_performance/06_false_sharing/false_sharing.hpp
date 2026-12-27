// false_sharing: solution

#pragma once

#include <atomic>
#include <cstddef>
#include <vector>

// The standard has std::hardware_destructive_interference_size for this number, but not every library offers it, and
// GCC warns that it can change with compiler flags. Most projects define a constant. Apple's chips use 128 bytes.
inline constexpr std::size_t cache_line = 64;

class ShardedCounter {
public:
    explicit ShardedCounter(std::size_t shards) : shards_(shards) {}

    void add(std::size_t shard, long n) { shards_[shard].value.fetch_add(n, std::memory_order_relaxed); }

    long total() const {
        long sum = 0;
        for (const auto& s : shards_) sum += s.value.load(std::memory_order_relaxed);
        return sum;
    }

    const void* address(std::size_t shard) const { return &shards_[shard]; }

private:
    // alignas on the type, not on the vector: every element must start a new line. Since C++17, std::vector
    // respects such large alignments when it allocates. The price is 56 wasted bytes per shard, so do this only for
    // the few variables that several threads really hammer.
    struct alignas(cache_line) Shard {
        std::atomic<long> value{0};
    };
    std::vector<Shard> shards_;
};

// Grouped by WHO WRITES, not by what the names suggest. Each alignas starts a new line, and the member behind it shares
// that line. The alignment of the struct becomes 64 as well, so arrays of queues are fine too.
struct QueueState {
    alignas(cache_line) std::atomic<std::size_t> head{0};  // consumer
    std::size_t cached_tail = 0;

    alignas(cache_line) std::atomic<std::size_t> tail{0};  // producer
    std::size_t cached_head = 0;
};

// To find false sharing in a real program, use `perf c2c` on Linux. It lists the lines that travel between cores.
