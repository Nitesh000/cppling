// double_check: solution

#pragma once

#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

// The old Lazy had two mistakes. First, `ready_` was read without the lock while another thread wrote it: a data
// race. It isn't enough that a bool is small. The reader may see `ready_ == true` before it sees the value. Second,
// nobody checked again after getting the lock, so a thread that had to wait made the value once more, and replaced
// the object to which others already held a reference.

// A value that is made when somebody asks for it for the first time.
template <class T>
class Lazy {
public:
    explicit Lazy(std::function<T()> make) : make_(std::move(make)) {}

    const T& get() {
        // After the first time, call_once costs about one atomic read. If make_() throws, the flag stays open and
        // the next caller tries again.
        std::call_once(once_, [this] { value_ = make_(); });
        return *value_;
    }

    // The pattern can be written correctly, with std::atomic<bool> ready_ and a second check under the lock. It is
    // more code for no gain. Simply always locking the mutex is also right, and often fast enough. Measure.

private:
    std::function<T()> make_;
    std::optional<T> value_;
    std::once_flag once_;
};

struct Config {
    std::string name;
    int port;
};

// The configuration of the whole program. The first call loads it, all others get the same object.
inline const Config& app_config(Config (*load)()) {
    // Known as a "magic static" or a Meyers singleton. The compiler generates the locking, the object is destroyed at
    // the end of the program, and there is nothing to leak. Still, think twice before you make something global:
    // passing a Config as a parameter is easier to test.
    static const Config config = load();
    return config;
}
