// timing_wheel: solution

#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <list>
#include <unordered_map>
#include <utility>
#include <vector>

class TimingWheel {
public:
    using Id = std::uint64_t;
    using Callback = std::function<void()>;

    // `places` is a power of two.
    explicit TimingWheel(std::size_t places) : wheel_(std::bit_ceil(places)) {}

    Id schedule(std::uint64_t delay, Callback callback) {
        // At least 1. With 0 the timer would land at the current place, and wait for a
        // whole round.
        const std::uint64_t due = now_ + (delay == 0 ? 1 : delay);
        const Id id = next_id_++;
        auto& place = place_of(due);
        place.push_back({id, due, std::move(callback)});
        by_id_[id] = std::prev(place.end());
        return id;
    }

    bool cancel(Id id) {
        const auto it = by_id_.find(id);
        if (it == by_id_.end()) return false;
        place_of(it->second->due).erase(it->second);
        by_id_.erase(it);
        return true;
    }

    void tick() {
        ++now_;
        auto& place = place_of(now_);
        // A callback may change this list while we walk over it. So first note WHICH
        // timers are due, then run them one by one, and look each one up again: an
        // earlier callback may have cancelled it.
        due_now_.clear();
        for (const Timer& t : place)
            if (t.due == now_) due_now_.push_back(t.id);  // the others need more rounds

        for (const Id id : due_now_) {
            const auto it = by_id_.find(id);
            if (it == by_id_.end()) continue;
            // Take the callback out and forget the timer BEFORE the call. The callback
            // then sees a clean state, and can't cancel itself while it runs.
            const Callback callback = std::move(it->second->callback);
            place.erase(it->second);
            by_id_.erase(it);
            callback();
        }
    }

    std::size_t waiting() const { return by_id_.size(); }

private:
    struct Timer {
        Id id;
        std::uint64_t due;  // the tick at which it fires
        Callback callback;
    };
    using Place = std::list<Timer>;  // iterators stay valid when others are erased

    Place& place_of(std::uint64_t due) { return wheel_[due & (wheel_.size() - 1)]; }

    std::vector<Place> wheel_;
    std::unordered_map<Id, Place::iterator> by_id_;
    std::vector<Id> due_now_;  // a member, so its memory is used again in each tick
    std::uint64_t now_ = 0;
    Id next_id_ = 1;

    // For the hot path you would replace std::list by an intrusive list in a pool. If
    // many timers are far away, use several wheels, like the hands for seconds, minutes
    // and hours: a timer moves to the finer wheel when its time comes near.
};
