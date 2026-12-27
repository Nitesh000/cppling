// logical_clocks: Time without clocks
//
// Which of two events came first? On one computer you look at the clock. With
// several computers that fails: their clocks differ by milliseconds or more,
// and sometimes jump. In 1978 Leslie Lamport found a way out: don't measure
// time, count events.
//
// A LAMPORT CLOCK is one number per computer. It goes up by 1 for every event
// (sending a message is one). The number travels with each message, and the
// receiver first moves its own clock forward to that number if it is behind,
// then counts the arrival as an event of its own.
//
//     A:  1 --- 2 (sends a message that carries 2)
//               |
//               v
//     B:  1 --- 3 (receives it) --- 4
//
// If x caused y, then x has the smaller number. The reverse isn't true: a
// smaller number doesn't prove anything. For that you need a VECTOR CLOCK:
// one counter per computer. Clock x is "before" y if no counter of x is
// larger than in y and at least one is smaller. If both have a counter that
// is larger, neither knew about the other: the events are CONCURRENT.
//
//     {a:2, b:1}  is before          {a:2, b:3}
//     {a:2, b:1}  is concurrent with {a:1, b:2}
//
// Amazon's Dynamo and Riak use this to find conflicting writes.
//
// YOUR TASK: write the functions marked TODO.
//
//   * LamportClock: tick() for an event here, receive() for an arriving
//     message. Both return the new time.
//   * VectorClock: tick(), merge() and compare(). merge() keeps the larger
//     counter of each computer. A computer that isn't in the map counts as 0,
//     so {a:1} and {a:1, b:0} are equal.
//
// Check it:  ./cppling check logical_clocks
// Stuck?     ./cppling hint logical_clocks
#pragma once

#include <algorithm>
#include <cstdint>
#include <map>
#include <string>
#include <utility>

class LamportClock {
public:
    std::uint64_t time() const { return time_; }

    std::uint64_t tick() {
        // TODO
        return 0;
    }

    std::uint64_t receive(std::uint64_t message_time) {
        // TODO
        return 0;
    }

private:
    std::uint64_t time_ = 0;
};

enum class Order { equal, before, after, concurrent };

class VectorClock {
public:
    VectorClock() = default;
    explicit VectorClock(std::map<std::string, std::uint64_t> counters) : counters_(std::move(counters)) {}

    std::uint64_t get(const std::string& node) const {
        auto it = counters_.find(node);
        return it == counters_.end() ? 0 : it->second;
    }

    // An event happened on `node`.
    void tick(const std::string& node) {
        // TODO
    }

    // Take over everything that `other` knows.
    void merge(const VectorClock& other) {
        // TODO
    }

    // compare(x, y) == Order::before means: x is before y.
    friend Order compare(const VectorClock& x, const VectorClock& y) {
        // TODO
        return Order::equal;
    }

private:
    std::map<std::string, std::uint64_t> counters_;
};
