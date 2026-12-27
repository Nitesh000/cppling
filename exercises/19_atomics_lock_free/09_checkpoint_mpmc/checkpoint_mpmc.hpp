// checkpoint_mpmc: Checkpoint: a queue for everybody
//
// spsc_queue allows one producer and one consumer. Now any number of threads may push and pop. This design by Dmitry Vyukov is
// used, with small changes, in many job systems and loggers.
//
// Again it is a ring, and two positions count up for ever. New is a sequence number in every slot. It tells for whose turn the
// slot is ready. With capacity 4, slot 1 goes through this:
//
//     sequence 1    free, for the push at position 1
//     sequence 2    filled, for the pop at position 1                    (position + 1)
//     sequence 5    free, for the push at position 5, one round later    (position + capacity)
//     sequence 6    filled, for the pop at position 5 ...
//
// push:  Read the position p. Look at the sequence of slot p % capacity.
//          == p   It is my turn, if I get the position: CAS push_position_ from p to p + 1. The winner owns the slot, moves the
//                 value in, and announces it by setting the sequence to p + 1.
//          <  p   The slot still holds a value from one round ago: the queue is full.
//          >  p   Somebody else was faster. Read the position again.
// pop:   The same from the other side. Find out for yourself which numbers it has to compare and to set.
//
// YOUR TASK: write try_push, try_pop and the statistics. No mutex. ThreadSanitizer must be happy, and no memory order may be
// stronger than acquire/release.
//   try_push    returns false if the queue is full, and leaves `value` untouched then
//   try_pop     returns nothing if the queue is empty
//   accepted    how many values were pushed successfully so far
//   refused     how many times try_push returned false
//
// Check it:  ./cppling check checkpoint_mpmc
// Stuck?     ./cppling hint checkpoint_mpmc

#pragma once

#include <atomic>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

template <class T>
class MpmcQueue {
public:
    // The capacity must be at least 2: with a single slot, "filled" and "free one round later" would be the same number.
    explicit MpmcQueue(std::size_t capacity) : slots_(capacity) {
        // TODO
    }

    bool try_push(T&& value) {
        // TODO
        return false;
    }

    std::optional<T> try_pop() {
        // TODO
        return std::nullopt;
    }

    std::size_t accepted() const { return 0; }  // TODO
    std::size_t refused() const { return 0; }   // TODO

private:
    struct Slot {
        std::atomic<std::size_t> sequence;
        T value;
    };

    std::vector<Slot> slots_;
    alignas(64) std::atomic<std::size_t> push_position_ = 0;
    alignas(64) std::atomic<std::size_t> pop_position_ = 0;
};
