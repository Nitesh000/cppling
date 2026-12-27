// spsc_queue: One in, one out
//
// The fastest queue between two threads needs no lock and no CAS. The condition: exactly ONE thread pushes and exactly ONE
// thread pops ("single producer, single consumer"). Audio software, network cards and trading systems are full of them.
//
// It is a ring buffer: an array whose end is joined to its beginning.
//
//     slots:   [ . | . | c | d | e | . | . | . ]
//                        ^           ^
//                        head        tail
//                        next pop    next push
//
// The trick: only the consumer writes head_, only the producer writes tail_. Each of them reads the other's position to
// find out whether there is something to do. Let both simply count up, without ever going back. The slot is
// `position % capacity`, and the number of items is `tail - head`.
//
// The slots are normal memory. So moving a position is an announcement: "slot 5 is filled", or "slot 2 is free again". You know
// from publish_safely what announcements need. Your own position you may read relaxed, because nobody else writes it.
//
// YOUR TASK: write try_push and try_pop. They never wait. Give every atomic operation the weakest correct memory order.
//
// Check it:  ./cppling check spsc_queue
// Stuck?     ./cppling hint spsc_queue

#pragma once

#include <atomic>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

template <class T>
class SpscQueue {
public:
    explicit SpscQueue(std::size_t capacity) : slots_(capacity) {}

    // Called by the producer only. Returns false if the queue is full, and leaves `value` untouched then.
    bool try_push(T&& value) {
        // TODO
        return false;
    }

    // Called by the consumer only. Returns nothing if the queue is empty.
    std::optional<T> try_pop() {
        // TODO
        return std::nullopt;
    }

private:
    std::vector<T> slots_;
    // On different cache lines, so that the two threads don't slow each other down. The performance chapter has more on this.
    alignas(64) std::atomic<std::size_t> head_ = 0;
    alignas(64) std::atomic<std::size_t> tail_ = 0;
};
