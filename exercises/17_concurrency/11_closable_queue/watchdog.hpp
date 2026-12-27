// Used by the tests: ends the program with a clear message when something hangs.
#pragma once

#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <source_location>
#include <string>
#include <thread>
#include <utility>

class Watchdog {
public:
    explicit Watchdog(std::string what, std::source_location where = std::source_location::current())
        : thread_([this, what = std::move(what), where] {
              std::unique_lock lock(m_);
              if (cv_.wait_for(lock, std::chrono::seconds(8), [this] { return done_; })) return;
              std::cout << "\n  ✗ " << where.file_name() << ":" << where.line() << "\n    still waiting after 8 seconds: " << what
                        << "\n"
                        << std::flush;
              std::_Exit(1);
          }) {}
    Watchdog(const Watchdog&) = delete;
    Watchdog& operator=(const Watchdog&) = delete;
    ~Watchdog() {
        {
            std::lock_guard lock(m_);
            done_ = true;
        }
        cv_.notify_one();
        thread_.join();
    }

private:
    std::mutex m_;
    std::condition_variable cv_;
    bool done_ = false;
    std::thread thread_;  // last, so that everything it uses exists before it starts
};

// ThreadSanitizer can't look inside the precompiled standard library. When the last owner of an exception frees it, it
// misses how the library synchronises that, and reports a race that isn't there. This silences that single case.
extern "C" const char* __tsan_default_suppressions();
extern "C" const char* __tsan_default_suppressions() {
    return "race:exception_ptr::_M_release\nrace:exception_ptr::~exception_ptr\nrace:std::logic_error::~logic_error\n"
           "race:std::runtime_error::~runtime_error\nrace:std::__future_base::_Result\n";
}
