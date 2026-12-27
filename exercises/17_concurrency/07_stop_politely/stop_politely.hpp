// stop_politely: Please stop
//
// You can't kill a thread from outside: it could be holding a lock, or be halfway through a change. You can only
// ask it to stop, and it has to look. That is what std::stop_token is for. A jthread has one built in:
//
//     std::jthread painter([](std::stop_token stop) {
//         while (!stop.stop_requested()) paint_one_metre();
//     });
//     painter.request_stop();      // the destructor of jthread does this too, and then joins
//
// But a thread that sleeps in a condition variable doesn't look. std::condition_variable_any has a wait that also
// wakes up on a stop request:
//
//     bool ok = bell.wait(lock, stop, [&] { return something_to_do; });    // false: stopped, nothing to do
//
// YOUR TASK:
//   find_first  tests from, from + 1, from + 2 ... and returns the first number that matches. When a stop is
//               requested it gives up and returns nothing.
//   Background  runs `job` in its own single thread, once per call of trigger(). trigger() doesn't wait for the
//               job. The destructor stops the thread soon: a running job is finished, waiting ones may be dropped.
//
// Check it:  ./cppling check stop_politely
// Stuck?     ./cppling hint stop_politely

#pragma once

#include <condition_variable>
#include <functional>
#include <mutex>
#include <optional>
#include <stop_token>
#include <thread>
#include <utility>

inline std::optional<long> find_first(std::stop_token stop, long from, const std::function<bool(long)>& matches) {
    // TODO
    return std::nullopt;
}

class Background {
public:
    explicit Background(std::function<void()> job) : job_(std::move(job)) {
        // TODO
    }

    void trigger() {
        // TODO
    }

private:
    std::function<void()> job_;
};
