// rate_limiter_hunt: Bug hunt: the leaky token bucket
//
// A RATE LIMITER protects a service from clients that ask too often. The usual
// algorithm is the TOKEN BUCKET. Every client has a bucket that holds up to
// `burst` tokens. A request costs one token. New tokens drip in all the time,
// `per_second` of them each second, but a full bucket doesn't get fuller:
//
//          drip, drip      burst = 5, per_second = 2
//        |   o o   |       after a pause: 5 requests at once are fine
//        |  o o o  |       after that: 2 each second
//        +----v----+
//          a request takes one
//
// Nobody has to fill buckets in the background. It is enough to calculate, at the
// next request, how many tokens came in since the last one.
//
// The limiter below is in production. The complaints:
//   - "after a quiet weekend, one client sent 100000 requests in a second"
//   - "a client that asks every 100 ms with 5 per second is refused for ever"
//   - "then the clock was corrected by a second, and everybody was locked out"
//   - "the memory of the process grows a little every day"
//   - "retry_after says 0, and if I try again immediately, I'm refused"
//
// YOUR TASK: find and repair the bugs. The rules:
//   - a new client starts with a full bucket
//   - if the time goes backwards, no tokens come in and none are lost
//   - retry_after(client) is the shortest whole number of milliseconds after which
//     a request will be allowed, 0 if it would be allowed now
//   - cleanup() removes every client whose bucket is full: it's the same as a new
//     one. allow() calls cleanup() by itself at every 1000th call
//
// Check it:  ./cppling check rate_limiter_hunt
// Stuck?     ./cppling hint rate_limiter_hunt

#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <utility>

class RateLimiter {
public:
    using Ms = std::chrono::milliseconds;

    RateLimiter(int per_second, int burst, std::function<Ms()> now) : per_second_(per_second), burst_(burst), now_(std::move(now)) {}

    bool allow(const std::string& client) {
        Bucket& b = refill(client);
        if (b.tokens < 1) return false;
        b.tokens -= 1;
        return true;
    }

    Ms retry_after(const std::string& client) {
        const Bucket& b = refill(client);
        if (b.tokens >= 1) return Ms(0);
        return Ms((1 - b.tokens) / per_second_ * 1000);
    }

    void cleanup() {
        for (auto it = buckets_.begin(); it != buckets_.end(); ++it)
            if (it->second.tokens == burst_) buckets_.erase(it);
    }

    std::size_t clients() const { return buckets_.size(); }

private:
    struct Bucket {
        long tokens;
        Ms last;
    };

    Bucket& refill(const std::string& client) {
        const Ms now = now_();
        auto [it, is_new] = buckets_.try_emplace(client, Bucket{burst_, now});
        Bucket& b = it->second;
        b.tokens += (now - b.last).count() * per_second_ / 1000;
        b.last = now;
        return b;
    }

    int per_second_;
    int burst_;
    std::function<Ms()> now_;
    std::map<std::string, Bucket> buckets_;
};
