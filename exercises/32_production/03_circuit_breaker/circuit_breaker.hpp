// circuit_breaker: Stop calling a dead server
//
// If another service is down, each request waits for its timeout. Your threads
// all end up waiting, and now your service is down, too. That is how small
// failures become big ones. A CIRCUIT BREAKER works like the fuse at home:
//
//                  too many failures
//        CLOSED ----------------------> OPEN
//          ^                             |
//          | the trial call works        | after the cooldown
//          |                             v
//          +------------------------ HALF-OPEN
//                                        |  the trial call fails: OPEN again
//
//   closed     all calls go through. `limit` failures in a row open it, and a
//              success sets the count back to zero
//   open       all calls fail at once, without touching the other server
//   half-open  exactly ONE call may try. The others are refused meanwhile
//
// YOUR TASK: write `call`. It runs the action and returns its result.
//   - a failure is any exception. It goes on to the caller
//   - a refused call throws CircuitOpen, and the action doesn't run
//   - the cooldown starts when the breaker opens; when exactly `cooldown` has
//     passed, a trial is allowed
//   - calls that began while it was closed may end later, when it's open or
//     half-open. Their result must not change the state any more
//   - it is used by many threads. The mutex must not be locked while the action
//     runs, otherwise only one call at a time is possible
//
// Check it:  ./cppling check circuit_breaker
// Stuck?     ./cppling hint circuit_breaker

#pragma once

#include <chrono>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <utility>

struct CircuitOpen : std::runtime_error {
    CircuitOpen() : std::runtime_error("the circuit breaker is open") {}
};

class CircuitBreaker {
public:
    using Duration = std::chrono::milliseconds;
    using Now = std::function<Duration()>;

    CircuitBreaker(int limit, Duration cooldown, Now now) : limit_(limit), cooldown_(cooldown), now_(std::move(now)) {}

    template <class Action>
    auto call(Action action) -> decltype(action()) {
        // TODO
        return action();
    }

private:
    int limit_;
    Duration cooldown_;
    Now now_;
    std::mutex m_;
};
