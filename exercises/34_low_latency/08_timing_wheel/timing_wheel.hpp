// timing_wheel: A million alarm clocks
//
// "If there is no answer in 30 seconds, cancel the order." A busy server has a million
// such TIMEOUTS, and nearly all of them are cancelled before they fire. A sorted
// structure needs about 20 steps for each. A TIMING WHEEL needs one. It works like a
// clock with, say, 8 places:
//
//              0
//          7       1        Time moves on by one place per tick.
//        6           2      A timer for "in 3 ticks" goes into the third place from
//          5       3        the hand. When the hand arrives there, it fires.
//              4
//
// What about "in 20 ticks" on a wheel with 8 places? It goes round 2 times, and 4 places
// more. So the timers at a place remember how many full rounds are left, or simply the
// tick at which they are due. Linux, Netty and Kafka use wheels like this.
//
// YOUR TASK: complete `TimingWheel`.
//   - `schedule(delay, f)`: f runs in the delay-th call of `tick` from now. A delay of 0
//     counts as 1. Returns an id, which is never used again.
//   - `cancel(id)`: true if this timer was still waiting, and now never fires. It must not
//     search through all timers.
//   - `tick()`: moves on by one and runs what is due, in the order it was scheduled.
//     Look only at the timers of one place.
//   - A callback may itself call `schedule` and `cancel`, even for a timer that is due in
//     the same tick. It may throw nothing.
//   - `waiting()`: how many timers will still fire.
//
// Check it:  ./cppling check timing_wheel
// Stuck?     ./cppling hint timing_wheel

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
    explicit TimingWheel(std::size_t places) : wheel_(places) {}

    Id schedule(std::uint64_t delay, Callback callback) {
        (void)delay, (void)callback;
        return 0;  // TODO
    }

    bool cancel(Id id) {
        (void)id;
        return false;  // TODO
    }

    void tick() {
        // TODO
    }

    std::size_t waiting() const {
        return 0;  // TODO
    }

private:
    struct Timer {
        Id id;
        std::uint64_t due;  // the tick at which it fires
        Callback callback;
    };
    std::vector<std::list<Timer>> wheel_;
    // TODO: what else do you need, above all for `cancel`?
};
