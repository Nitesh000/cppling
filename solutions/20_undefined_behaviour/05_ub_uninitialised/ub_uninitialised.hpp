// ub_uninitialised: solution
#pragma once

#include <array>
#include <memory>
#include <string_view>
#include <vector>

// Default member initialisers. Player is still an aggregate, so
// Player{.lives = 5} keeps working.
struct Player {
    double x = 0;
    double y = 0;
    int lives = 3;
    bool visible = true;
};

class Timer {
public:
    explicit Timer(int seconds) : seconds_(seconds), left_(seconds) {}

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
    // left_ depends on a parameter, so the constructor sets it. The next person
    // who adds a constructor still can't forget running_.
    int seconds_;
    int left_;
    bool running_ = false;
};

// std::array is a plain array inside, so its ints have no value either. The
// empty braces set them to 0. std::vector does that by itself.
struct DiceStatistics {
    std::array<int, 6> counts{};

    void add(int dots) { ++counts[static_cast<std::size_t>(dots - 1)]; }
};

// "for_overwrite" is a promise: I write everything before I read anything. Good
// for a buffer that a file is read into, wrong for counters. A plain vector is
// the simplest answer: it starts with zeros and needs no copy at the end.
inline std::vector<int> count_letters(std::string_view text) {
    std::vector<int> counts(26);
    for (char c : text)
        if (c >= 'a' && c <= 'z') ++counts[static_cast<std::size_t>(c - 'a')];
    return counts;
}
