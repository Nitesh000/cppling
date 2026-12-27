// latency_histogram: The average hides the pain
//
// 990 requests take 1 ms and 10 take 1 second. The average is 11 ms, which not one
// single request needed. Engineers look at PERCENTILES instead: "p99 = 1 ms" means
// that 99% of the requests took 1 ms or less. The slow end is called the TAIL.
//
// To find a percentile you could store and sort all measurements. In a trading
// system that takes a million of them per second, that is too slow and too much.
// So one counts in BUCKETS, whose width grows with the value. Small values are
// exact, big ones have a small RELATIVE error:
//
//     values      0 ... 63     64 ... 127     128 ... 255     256 ... 511
//     width       1            2              4               8
//     buckets     64           32             32              32
//
// 1 hour has more nanoseconds than 1 microsecond, but both need just 32 buckets for
// each doubling. All 64-bit numbers together fit into 64 + 58 * 32 buckets. The
// famous HdrHistogram library works like this.
//
// YOUR TASK: complete the class.
//   - `bucket_of` is the index of a value, `highest_in` the biggest value that falls
//     into a bucket. For a value >= 64, look at the position of its highest 1: that
//     bit and the 5 bits after it choose the bucket.
//   - `record` counts a value. No loops, no allocations.
//   - `percentile(p)`, 0 < p <= 100: the smallest bucket so that at least p percent
//     of all values are in it or below it. Return its highest value, but never more
//     than `max()`. 0 if nothing was recorded.
//   - `merge` adds another histogram, for example that of another thread.
//
// Check it:  ./cppling check latency_histogram
// Stuck?     ./cppling hint latency_histogram

#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>

class LatencyHistogram {
public:
    static constexpr std::size_t bucket_count = 64 + 58 * 32;

    static constexpr std::size_t bucket_of(std::uint64_t value) noexcept {
        (void)value;
        return 0;  // TODO
    }

    static constexpr std::uint64_t highest_in(std::size_t bucket) noexcept {
        (void)bucket;
        return 0;  // TODO
    }

    void record(std::uint64_t value) noexcept {
        (void)value;  // TODO
    }

    std::uint64_t percentile(double p) const noexcept {
        (void)p;
        return 0;  // TODO
    }

    void merge(const LatencyHistogram& other) noexcept {
        (void)other;  // TODO
    }

    std::uint64_t count() const noexcept { return count_; }
    std::uint64_t max() const noexcept { return max_; }

private:
    std::array<std::uint64_t, bucket_count> counts_{};
    std::uint64_t count_ = 0;
    std::uint64_t max_ = 0;
};
