// virtual_event_loop: solution

#pragma once

#include <chrono>
#include <coroutine>
#include <map>

class EventLoop {
public:
    using Time = std::chrono::milliseconds;

    EventLoop() = default;
    EventLoop(const EventLoop&) = delete;  // sleeping coroutines hold references to this loop
    EventLoop& operator=(const EventLoop&) = delete;

    ~EventLoop() {
        // Destroying one coroutine can run destructors that do almost anything, so take each timer out first.
        while (!timers_.empty()) take_first().destroy();
    }

    Time now() const { return now_; }

    auto sleep(Time duration) {
        struct Awaiter {
            EventLoop& loop;
            Time due;
            bool await_ready() const { return false; }  // also for 0 ms: give the others a chance
            void await_suspend(std::coroutine_handle<> h) { loop.timers_.emplace(due, h); }
            void await_resume() const {}
        };
        return Awaiter{*this, now_ + duration};
    }

    void run() {
        while (!timers_.empty()) step();
    }

    void run_until(Time t) {
        while (!timers_.empty() && timers_.begin()->first <= t) step();
        now_ = t;
    }

private:
    void step() {
        now_ = timers_.begin()->first;
        take_first().resume();  // may add new timers, or none
    }

    std::coroutine_handle<> take_first() {
        auto h = timers_.begin()->second;
        timers_.erase(timers_.begin());
        return h;
    }

    Time now_{0};
    // A multimap is sorted, and keeps equal keys in the order of insertion (guaranteed since C++11). A std::priority_queue
    // is faster but doesn't, so it needs a running number as a tie-breaker. Loops with many timers use a "timing wheel".
    //
    // A real loop waits here for the next timer OR for data on a socket, with one system call: epoll_wait on Linux, kevent on
    // macOS. If the clock and the waiting are behind an interface, the same loop runs in production and in tests.
    std::multimap<Time, std::coroutine_handle<>> timers_;
};
