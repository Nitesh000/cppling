// rule_of_zero: The best code is no code
//
// The class below works. Its author followed the rule of three and wrote the
// destructor, the copy constructor and the copy assignment by hand. That is 40
// lines in which every new member needs four changes, and a mistake crashes.
//
// The "rule of zero" says: don't. Let every member take care of itself, like
// std::string, std::vector and std::unique_ptr do. Then the functions the
// compiler makes are all correct, and you write none of them:
//
//     struct Recipe {
//         std::string title;
//         std::vector<std::string> steps;
//     };                     // copies, moves and cleans up perfectly
//
// There is a bonus: a class with a hand-written destructor or copy gets no
// automatic MOVE functions, so the class below is copied where it could be
// moved cheaply. More about this in the next chapter.
//
// YOUR TASK: refactor Player to the rule of zero.
//   - Its public functions behave exactly as before.
//   - No `new`, no `delete`, no destructor, no copy functions. The constructor
//     that takes a name stays.
//
// Check it:  ./cppling check rule_of_zero
// Stuck?     ./cppling hint rule_of_zero

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <string>

class Player {
public:
    explicit Player(const std::string& name)
        : name_(new char[name.size() + 1]), scores_(nullptr), count_(0), capacity_(0) {
        std::memcpy(name_, name.c_str(), name.size() + 1);
    }

    Player(const Player& other)
        : name_(new char[std::strlen(other.name_) + 1]),
          scores_(new int[other.capacity_]),
          count_(other.count_),
          capacity_(other.capacity_) {
        std::strcpy(name_, other.name_);
        std::copy_n(other.scores_, count_, scores_);
    }

    Player& operator=(const Player& other) {
        if (this == &other) return *this;
        char* name = new char[std::strlen(other.name_) + 1];
        std::strcpy(name, other.name_);
        int* scores = new int[other.capacity_];
        std::copy_n(other.scores_, other.count_, scores);
        delete[] name_;
        delete[] scores_;
        name_ = name;
        scores_ = scores;
        count_ = other.count_;
        capacity_ = other.capacity_;
        return *this;
    }

    ~Player() {
        delete[] name_;
        delete[] scores_;
    }

    std::string name() const { return name_; }

    void add_score(int score) {
        if (count_ == capacity_) {
            capacity_ = capacity_ == 0 ? 4 : capacity_ * 2;
            int* bigger = new int[capacity_];
            std::copy_n(scores_, count_, bigger);
            delete[] scores_;
            scores_ = bigger;
        }
        scores_[count_++] = score;
    }

    std::size_t games() const { return count_; }

    // The best score, or 0 before the first game.
    int best() const {
        return count_ == 0 ? 0 : *std::max_element(scores_, scores_ + count_);
    }

private:
    char* name_;
    int* scores_;
    std::size_t count_;
    std::size_t capacity_;
};
