// seqlock: Read first, ask later
//
// A price changes a thousand times per second, and many threads read it. With a std::shared_mutex every reader has to write to
// the lock, and that makes them wait for each other. A seqlock turns it around: readers write nothing at all. They read, then
// check whether somebody was writing in the meantime, and if so, they try again. The Linux kernel tells you the time that way.
//
// The heart is a sequence number. Odd means "a write is going on":
//
//     writer (only one)                   reader
//     sequence = odd                      before = sequence
//     write the data                      read the data
//     sequence = next even                after = sequence
//                                         good if before == after, and even
//
// While a reader reads, the writer may be writing. With normal variables that would be a data race, even though we throw the
// result away. So the fields must be atomics too. That also gives us the orders we need:
//
//   writer   The even number is an announcement: all fields are finished. And no field may become visible before the odd number. A
//            RELEASE store of a field keeps the earlier store of the odd number before it.
//   reader   The first look at the sequence receives the announcement. And the second look must not happen before the
//            fields are read. ACQUIRE loads of the fields keep it behind them.
//
// (You will also see versions with std::atomic_thread_fence. They are correct too, but ThreadSanitizer doesn't understand
// fences, so don't use them here.)
//
// YOUR TASK: write the three functions. No mutex.
//
// Check it:  ./cppling check seqlock
// Stuck?     ./cppling hint seqlock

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
        // TODO
    }

    // One attempt. Returns nothing if a write got in the way.
    std::optional<Quote> try_load() const {
        // TODO
        return std::nullopt;
    }

    // Tries until it works.
    Quote load() const {
        // TODO
        return {};
    }

    // Even: no write is going on. Goes up by 2 with every store().
    std::uint64_t sequence() const { return sequence_.load(std::memory_order_acquire); }

private:
    std::atomic<std::uint64_t> sequence_ = 0;
    // TODO: the data
};
