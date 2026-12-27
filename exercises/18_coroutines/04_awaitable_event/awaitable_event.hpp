// awaitable_event: Wake me when it happens
//
// Coroutines shine when they wait. `co_await x` works for every x with three functions. This one waits for a kettle:
//
//     struct Boiled {
//         Kettle& kettle;
//         bool await_ready() { return kettle.hot(); }                    // no need to stop?
//         void await_suspend(std::coroutine_handle<> h) {                // we have stopped
//             kettle.when_hot([h] { h.resume(); });                      // somebody will call us
//         }
//         int await_resume() { return kettle.degrees(); }                // the value of co_await
//     };
//
// While the coroutine sleeps, no thread is blocked. It is just a small object in memory with a note: "resume me". That is
// how one thread can serve a hundred thousand connections.
//
// If your object isn't an awaiter itself, give it an `operator co_await` that returns one.
//
// YOUR TASK:
//   Event         co_await event; stops until somebody calls set(). Several coroutines can wait, set() resumes all of them in
//                 the order in which they came. After set(), nobody stops any more. A second set() does nothing.
//   next_value    int v = co_await next_value(sensor); turns the callbacks of sensor.hpp into a co_await.
//
// Check it:  ./cppling check awaitable_event
// Stuck?     ./cppling hint awaitable_event

#pragma once

#include <coroutine>
#include <vector>

#include "sensor.hpp"

class Event {
public:
    void set() {
        // TODO
    }

    auto operator co_await() {
        return std::suspend_never{};  // TODO: doesn't wait for anything
    }
};

struct SensorAwaiter {
    Sensor& sensor;

    // TODO
    bool await_ready() { return true; }
    void await_suspend(std::coroutine_handle<>) {}
    int await_resume() { return 0; }
};

inline SensorAwaiter next_value(Sensor& sensor) { return {sensor}; }
