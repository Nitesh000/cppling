// stop_politely: solution

#pragma once

#include <condition_variable>
#include <functional>
#include <mutex>
#include <optional>
#include <stop_token>
#include <thread>
#include <utility>

inline std::optional<long> find_first(std::stop_token stop, long from, const std::function<bool(long)>& matches) {
    // stop_requested() is cheap (one atomic read). If one step takes only nanoseconds, look every 1000 steps or so.
    for (long n = from; !stop.stop_requested(); ++n)
        if (matches(n)) return n;
    return std::nullopt;
}

class Background {
public:
    explicit Background(std::function<void()> job)
        : job_(std::move(job)), thread_([this](std::stop_token stop) { run(stop); }) {}

    void trigger() {
        {
            std::lock_guard lock(mutex_);
            ++waiting_;  // a counter, not a bool: two triggers mean two runs
        }
        wake_.notify_one();
    }

    // No destructor needed. ~jthread requests the stop, which wakes the wait below, and joins.

private:
    void run(std::stop_token stop) {
        while (true) {
            {
                std::unique_lock lock(mutex_);
                // Hand-made alternatives (a `bool stopping_` and a notify_all in the destructor) are what everybody
                // wrote before C++20. They work, but it is easy to forget the lock around the flag and miss the wake-up.
                if (!wake_.wait(lock, stop, [this] { return waiting_ > 0; })) return;
                if (stop.stop_requested()) return;  // stopped, although there is work: drop it
                --waiting_;
            }
            job_();  // outside the lock, so that trigger() never has to wait for a job
        }
    }

    std::function<void()> job_;
    std::mutex mutex_;
    std::condition_variable_any wake_;
    int waiting_ = 0;
    // Last: members are created from top to bottom and destroyed from bottom to top. So the thread starts when
    // everything it uses exists, and it has ended before any of that goes away.
    std::jthread thread_;
};
