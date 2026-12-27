// double_check: Bug hunt: the double check that isn't
//
// Some things are expensive to create, so you make them on first use. With threads, two of them can be "first". A
// lock helps, but then everybody needs it for ever, although it only matters once. So people invented the "double-
// checked locking" pattern, and got it wrong for decades, in C++ and in Java.
//
// C++ has two tools that do it right. A static variable inside a function is initialised exactly once, and other
// threads wait for it:
//
//     const Atlas& atlas() {
//         static const Atlas a = draw_the_whole_world();
//         return a;
//     }
//
// And std::call_once does the same for anything else, such as members of a class:
//
//     std::once_flag flag;                               // one per thing, stored next to it
//     std::call_once(flag, [&] { hoist_the_sails(); });  // only the first call runs it. All return when it is done
//
// YOUR TASK: Lazy and app_config both try to be clever. Repair them: `make` and `load` run once, no data race, no
// memory leak. Keep the interface.
//
// Check it:  ./cppling check double_check
// Stuck?     ./cppling hint double_check

#pragma once

#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

// A value that is made when somebody asks for it for the first time.
template <class T>
class Lazy {
public:
    explicit Lazy(std::function<T()> make) : make_(std::move(make)) {}

    const T& get() {
        if (!ready_) {
            std::lock_guard lock(mutex_);
            value_ = make_();
            ready_ = true;
        }
        return *value_;
    }

private:
    std::function<T()> make_;
    std::optional<T> value_;
    std::mutex mutex_;
    bool ready_ = false;
};

struct Config {
    std::string name;
    int port;
};

// The configuration of the whole program. The first call loads it, all others get the same object.
inline const Config& app_config(Config (*load)()) {
    static const Config* config = nullptr;
    if (config == nullptr) config = new Config(load());
    return *config;
}
