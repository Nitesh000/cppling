// logical_clocks: solution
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
        return ++time_;
    }

    std::uint64_t receive(std::uint64_t message_time) {
        // max, not assignment: a clock never runs backwards, even if the
        // sender is far behind. The +1 makes the arrival later than the
        // sending, which is the whole promise of this clock.
        time_ = std::max(time_, message_time) + 1;
        return time_;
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
        ++counters_[node];
    }

    // Take over everything that `other` knows.
    void merge(const VectorClock& other) {
        for (const auto& [node, count] : other.counters_) {
            auto& mine = counters_[node];
            mine = std::max(mine, count);
        }
    }

    // compare(x, y) == Order::before means: x is before y.
    friend Order compare(const VectorClock& x, const VectorClock& y) {
        // Look at both maps: a computer that only one side knows about still
        // counts. get() turns "missing" into 0, so there is no special case.
        bool x_ahead = false;
        bool y_ahead = false;
        for (const auto* clock : {&x, &y})
            for (const auto& [node, count] : clock->counters_) {
                x_ahead |= x.get(node) > y.get(node);
                y_ahead |= x.get(node) < y.get(node);
            }
        if (x_ahead && y_ahead) return Order::concurrent;
        if (x_ahead) return Order::after;
        if (y_ahead) return Order::before;
        return Order::equal;
        // This is a partial order, so C++ could express it as operator<=>
        // returning std::partial_ordering, where concurrent is "unordered".
        // A named enum is easier to read where the result is used.
    }

private:
    std::map<std::string, std::uint64_t> counters_;
};
