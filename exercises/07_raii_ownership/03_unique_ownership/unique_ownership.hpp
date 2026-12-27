// unique_ownership: One robot, one owner
//
// Who deletes an object made with `new`? With raw pointers the answer is a
// comment nobody reads. std::unique_ptr puts it into the type: this pointer is
// the ONLY owner, and when it goes, the object goes too.
//
//     auto cake = std::make_unique<Cake>("lemon");   // creates and owns a Cake
//     cake->slice();                                 // used like any pointer
//     Cake* look = cake.get();                       // look, but don't own
//
// A unique_ptr can't be copied, as then there would be two owners. It can be
// moved: `std::move(cake)` says "I give it away", and `cake` is empty after it.
//
//     eat(std::move(cake));      // a function taking std::unique_ptr<Cake>
//
// So the types in a function's signature tell the whole story:
//
//     std::unique_ptr<Cake>   ownership changes hands
//     Cake& or Cake*          only borrowed, never delete it (* may be null)
//
// YOUR TASK: finish build_robot and the class Garage. The comments say what
// each function does. No `new` and no `delete` anywhere.
//
// Check it:  ./cppling check unique_ownership
// Stuck?     ./cppling hint unique_ownership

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

// Creates a robot with a full battery (100) and gives it to the caller.
inline std::unique_ptr<Robot> build_robot(const std::string& name) {
    // TODO
    (void)name;
    return nullptr;
}

class Garage {
public:
    // Takes over the robot. An empty pointer is ignored.
    void park(std::unique_ptr<Robot> robot) {
        // TODO
        (void)robot;
    }

    // Lends the robot with this name, or returns nullptr if there is none. The
    // garage stays the owner.
    Robot* find(const std::string& name) const {
        // TODO
        (void)name;
        return nullptr;
    }

    // Gives the robot away: the caller becomes the owner, and the robot is no
    // longer in the garage. Returns an empty pointer if there is none.
    std::unique_ptr<Robot> release(const std::string& name) {
        // TODO
        (void)name;
        return nullptr;
    }

    std::size_t size() const { return robots_.size(); }

private:
    std::vector<std::unique_ptr<Robot>> robots_;
};
