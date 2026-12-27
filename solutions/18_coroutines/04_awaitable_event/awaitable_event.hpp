// awaitable_event: solution

#pragma once

#include <coroutine>
#include <utility>
#include <vector>

#include "sensor.hpp"

class Event {
public:
    void set() {
        if (std::exchange(set_, true)) return;
        // Take the list out first. A resumed coroutine runs right here, inside this loop, and may do anything: wait for
        // other events, or even destroy this one. So don't touch members while resuming.
        auto waiting = std::exchange(waiting_, {});
        for (auto h : waiting) h.resume();
    }

    auto operator co_await() {
        struct Awaiter {
            Event& event;
            bool await_ready() const { return event.set_; }  // stopping costs a little, so skip it if we can
            void await_suspend(std::coroutine_handle<> h) { event.waiting_.push_back(h); }
            void await_resume() const {}
        };
        return Awaiter{*this};
    }

private:
    bool set_ = false;
    // Libraries avoid this allocation: the awaiters live in the coroutine frames anyway, so they can be linked into a
    // list themselves. And an event that is set from another thread needs an atomic or a mutex on top.
    std::vector<std::coroutine_handle<>> waiting_;
};

struct SensorAwaiter {
    Sensor& sensor;
    int value = 0;  // the awaiter lives in the coroutine frame while we wait, so the callback may write into it

    bool await_ready() { return false; }  // only the sensor knows
    void await_suspend(std::coroutine_handle<> h) {
        sensor.request([this, h](int v) {
            value = v;
            h.resume();
        });
        // The callback may have run already, inside request(). Then the coroutine has moved on and `this` is gone. So
        // nothing may follow here.
    }
    int await_resume() { return value; }
};

inline SensorAwaiter next_value(Sensor& sensor) { return {sensor}; }
