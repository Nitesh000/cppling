// seqlock: solution

#pragma once

#include <atomic>
#include <cstdint>
#include <optional>
#include <thread>

struct Quote {
    long bid = 0;
    long ask = 0;
    long volume = 0;
};

class QuoteBoard {
public:
    // Called by one single thread.
    void store(const Quote& q) {
        const auto s = sequence_.load(std::memory_order_relaxed);  // nobody else writes it
        sequence_.store(s + 1, std::memory_order_relaxed);
        // Release on each field: a reader that sees one of the new values also sees that the sequence is odd (or later), and
        // its second look will notice. With relaxed stores, a field could become visible before the odd number.
        bid_.store(q.bid, std::memory_order_release);
        ask_.store(q.ask, std::memory_order_release);
        volume_.store(q.volume, std::memory_order_release);
        sequence_.store(s + 2, std::memory_order_release);
    }

    // One attempt. Returns nothing if a write got in the way.
    std::optional<Quote> try_load() const {
        const auto before = sequence_.load(std::memory_order_acquire);
        if (before % 2 == 1) return std::nullopt;
        Quote q{bid_.load(std::memory_order_acquire), ask_.load(std::memory_order_acquire), volume_.load(std::memory_order_acquire)};
        // The acquire loads above stay before this one, so it may be relaxed itself.
        if (sequence_.load(std::memory_order_relaxed) != before) return std::nullopt;
        return q;
    }

    // Tries until it works.
    Quote load() const {
        while (true) {
            if (auto q = try_load()) return *q;
            std::this_thread::yield();
        }
    }

    // Even: no write is going on. Goes up by 2 with every store().
    std::uint64_t sequence() const { return sequence_.load(std::memory_order_acquire); }

private:
    std::atomic<std::uint64_t> sequence_ = 0;
    std::atomic<long> bid_ = 0;
    std::atomic<long> ask_ = 0;
    std::atomic<long> volume_ = 0;
};

// The writer never waits, whatever the readers do. The price: with constant writing, a reader can fail again and again. And it
// only works for plain data. Following a pointer that was read halfway through a write would be a disaster, before the check
// could tell us. Large blocks of data are copied word by word, as std::atomic_ref or arrays of atomics allow.
