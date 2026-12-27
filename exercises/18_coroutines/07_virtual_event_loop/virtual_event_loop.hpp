// virtual_event_loop: One thread, many things
//
// Node.js, Python's asyncio, nginx and every graphical program have the same heart: an event loop. One single thread
// takes the next thing that is due and does it, again and again. With coroutines you can write the "things" as
// straight code:
//
//     Job blink(EventLoop& loop) {
//         while (true) {
//             lamp.toggle();
//             co_await loop.sleep(500ms);        // the loop does other things meanwhile
//         }
//     }
//
//     timers:   [ 30ms: h2 | 45ms: h1 | 500ms: h3 ]     the handle of each sleeping coroutine, sorted by time
//
// Our loop has a trick that is worth gold in tests: its clock is not real. When nothing is due, the loop doesn't
// wait, it simply puts the clock forward to the next timer. An hour of sleep takes no time at all, and each run gives the
// same result.
//
// YOUR TASK: write the loop. It starts at 0 ms.
//   co_await loop.sleep(d)  goes on when d has passed. Coroutines that are due at the same time go on in the order in which
//                           they went to sleep. sleep(0ms) still stops, and lets the others go first.
//   run()                   goes on until nobody sleeps any more.
//   run_until(t)            does everything that is due up to and including t, then sets the clock to t.
//   ~EventLoop              destroys coroutines that are still asleep. (Job, in job.hpp, frees itself when it ends.)
//
// Check it:  ./cppling check virtual_event_loop
// Stuck?     ./cppling hint virtual_event_loop

#pragma once

#include <chrono>
#include <coroutine>

class EventLoop {
public:
    using Time = std::chrono::milliseconds;

    Time now() const { return now_; }

    auto sleep(Time duration) {
        return std::suspend_never{};  // TODO
    }

    void run() {
        // TODO
    }

    void run_until(Time t) {
        // TODO
    }

private:
    Time now_{0};
};
