// rate_limiter_hunt: solution

#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <utility>

class RateLimiter {
public:
    using Ms = std::chrono::milliseconds;

    RateLimiter(int per_second, int burst, std::function<Ms()> now)
        : per_second_(per_second), full_(burst * token), now_(std::move(now)) {}

    bool allow(const std::string& client) {
        if (++calls_ % 1000 == 0) cleanup();
        Bucket& b = refill(client);
        if (b.level < token) return false;
        b.level -= token;
        return true;
    }

    Ms retry_after(const std::string& client) {
        const Bucket& b = refill(client);
        if (b.level >= token) return Ms(0);
        // Round up: after 333 ms, 333.33 ms have not passed.
        return Ms((token - b.level + per_second_ - 1) / per_second_);
    }

    void cleanup() {
        const Ms now = now_();
        // Nobody refilled the buckets of clients that went away, so calculate
        // their level first. std::erase_if also avoids the invalid iterator that
        // `erase(it)` followed by `++it` leaves behind.
        std::erase_if(buckets_, [&](auto& entry) { return level_at(entry.second, now) >= full_; });
    }

    std::size_t clients() const { return buckets_.size(); }

private:
    // We count thousandths of a token. In one millisecond exactly `per_second`
    // of them come in. Whole numbers, nothing is rounded, nothing gets lost. A
    // double would work as well, if you accept tiny errors at the borders.
    static constexpr long token = 1000;

    struct Bucket {
        long level;
        Ms last;
    };

    long level_at(const Bucket& b, Ms now) const {
        const long passed = std::max<long>(0, static_cast<long>((now - b.last).count()));
        return std::min(full_, b.level + passed * per_second_);
    }

    Bucket& refill(const std::string& client) {
        const Ms now = now_();
        Bucket& b = buckets_.try_emplace(client, Bucket{full_, now}).first->second;
        b.level = level_at(b, now);
        b.last = now;
        return b;
    }

    long per_second_;
    long full_;
    std::function<Ms()> now_;
    std::map<std::string, Bucket> buckets_;
    unsigned long calls_ = 0;
};

// Outside of tests use std::chrono::steady_clock: it never goes back. The
// system clock does, when it is corrected. With several servers the buckets
// usually live in Redis, or every server gets its share of the limit.
