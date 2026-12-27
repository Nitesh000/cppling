// latency_histogram: solution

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
        if (value < 64) return static_cast<std::size_t>(value);
        // Shift until 6 bits are left: a 1 followed by 5 bits, so 32 to 63.
        // bit_width is a single instruction on most processors.
        const int shift = std::bit_width(value) - 6;  // 1 for 64 ... 127
        return static_cast<std::size_t>(shift) * 32 + static_cast<std::size_t>(value >> shift);
    }

    static constexpr std::uint64_t highest_in(std::size_t bucket) noexcept {
        if (bucket < 64) return bucket;
        // The way back. `(top + 1) << shift` would overflow for the last bucket, so
        // fill the lower bits with ones instead.
        const std::size_t shift = bucket / 32 - 1;
        const std::uint64_t top = bucket - shift * 32;
        return (top << shift) | ((std::uint64_t{1} << shift) - 1);
    }

    void record(std::uint64_t value) noexcept {
        ++counts_[bucket_of(value)];
        ++count_;
        max_ = std::max(max_, value);
    }

    std::uint64_t percentile(double p) const noexcept {
        if (count_ == 0) return 0;
        // How many values must be at or below the answer? At least one.
        const auto wanted = std::max<std::uint64_t>(
            1, static_cast<std::uint64_t>(std::ceil(p * static_cast<double>(count_) / 100.0)));
        std::uint64_t seen = 0;
        for (std::size_t i = 0; i < bucket_count; ++i) {
            seen += counts_[i];
            // Report the upper end: a latency report should never look too good. The
            // error is at most 1/32, about 3%.
            if (seen >= wanted) return std::min(highest_in(i), max_);
        }
        return max_;
    }

    void merge(const LatencyHistogram& other) noexcept {
        // This is why histograms are so practical: counts can be added. Percentiles
        // can't. The average of two p99 values means nothing.
        for (std::size_t i = 0; i < bucket_count; ++i) counts_[i] += other.counts_[i];
        count_ += other.count_;
        max_ = std::max(max_, other.max_);
    }

    std::uint64_t count() const noexcept { return count_; }
    std::uint64_t max() const noexcept { return max_; }

private:
    std::array<std::uint64_t, bucket_count> counts_{};
    std::uint64_t count_ = 0;
    std::uint64_t max_ = 0;
};

// One more trap when you measure: if the test program waits for each answer before it
// sends the next request, then one pause of 1 second gives one bad value, although
// thousands of users would have waited. This is called "coordinated omission". Measure
// from the time a request SHOULD have been sent.
