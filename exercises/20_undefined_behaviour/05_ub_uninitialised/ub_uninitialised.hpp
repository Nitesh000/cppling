// ub_uninitialised: Bug hunt: the ghost in the memory
//
// `int x;` in a function has no value. Not zero: whatever was there before.
// Members of a class have the same problem. A fresh program mostly finds
// zeros in its memory, so everything looks fine, and after an hour of work
// strange things happen. "Works on my computer" often means this.
//
// The best cure is a value right at the declaration of the member. Then no
// constructor can forget it:
//
//     struct Lamp {
//         int brightness = 100;
//         bool on = false;
//     };
//
// Tools: Clang's MemorySanitizer and valgrind find reads of such values.
// The tests here fill the memory with rubbish before they create an object.
//
// YOUR TASK: give everything a proper start. The comments say which one.
//
// Check it:  ./cppling check ub_uninitialised
// Stuck?     ./cppling hint ub_uninitialised
#pragma once

#include <array>
#include <memory>
#include <string_view>
#include <vector>

// A player starts at position 0/0 with 3 lives and can be seen.
struct Player {
    double x;
    double y;
    int lives;
    bool visible;
};

// A new timer has all its time left and isn't running.
class Timer {
public:
    explicit Timer(int seconds) : seconds_(seconds) {}

    int left() const { return left_; }
    bool running() const { return running_; }
    void start() { running_ = true; }
    void tick() {
        if (running_ && left_ > 0) --left_;
    }
    void reset() {
        left_ = seconds_;
        running_ = false;
    }

private:
    int seconds_;
    int left_;
    bool running_;
};

// Counts dice results. All counts start at 0.
struct DiceStatistics {
    std::array<int, 6> counts;

    void add(int dots) { ++counts[static_cast<std::size_t>(dots - 1)]; }
};

// How often each letter from a to z occurs in the text.
inline std::vector<int> count_letters(std::string_view text) {
    auto counts = std::make_unique_for_overwrite<int[]>(26);
    for (char c : text)
        if (c >= 'a' && c <= 'z') ++counts[static_cast<std::size_t>(c - 'a')];
    return std::vector<int>(counts.get(), counts.get() + 26);
}
