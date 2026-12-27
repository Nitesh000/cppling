// unique_ownership: solution

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct Robot {
    std::string name;
    int battery;

    Robot(std::string n, int b) : name(std::move(n)), battery(b) { ++alive; }
    ~Robot() { --alive; }
    Robot(const Robot&) = delete;
    Robot& operator=(const Robot&) = delete;

    static inline int alive = 0;  // for the tests
};

// make_unique passes its arguments to the constructor. The result needs no
// std::move: a returned value goes to the caller anyway.
inline std::unique_ptr<Robot> build_robot(const std::string& name) {
    return std::make_unique<Robot>(name, 100);
}

class Garage {
public:
    // Taking the unique_ptr by value is the standard "sink" signature: callers
    // must write std::move, so they see that they give something away.
    void park(std::unique_ptr<Robot> robot) {
        if (robot) robots_.push_back(std::move(robot));
    }

    // A raw pointer is perfectly fine for borrowing. In modern C++ it means
    // "I don't own this, and it may be null". Don't return a reference to the
    // unique_ptr: that would let callers empty it.
    Robot* find(const std::string& name) const {
        for (const auto& r : robots_)  // const auto&: copying is impossible here
            if (r->name == name) return r.get();
        return nullptr;
    }

    std::unique_ptr<Robot> release(const std::string& name) {
        for (auto it = robots_.begin(); it != robots_.end(); ++it) {
            if ((*it)->name != name) continue;
            // Move it out first. erase then removes only the empty pointer.
            // (Not robots_[i].release(): that member function returns a raw
            // pointer and nobody would own the robot any more.)
            auto robot = std::move(*it);
            robots_.erase(it);
            return robot;
        }
        return nullptr;
    }

    std::size_t size() const { return robots_.size(); }

private:
    std::vector<std::unique_ptr<Robot>> robots_;
};
