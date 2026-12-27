// rule_of_zero: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

class Player {
public:
    // By value and moved: the next chapter explains why this is a good habit.
    // `const std::string& name` with `name_(name)` is right as well.
    explicit Player(std::string name) : name_(std::move(name)) {}

    // Returning a reference saves a copy for callers that only look.
    const std::string& name() const { return name_; }

    void add_score(int score) { scores_.push_back(score); }

    std::size_t games() const { return scores_.size(); }

    int best() const { return scores_.empty() ? 0 : *std::ranges::max_element(scores_); }

private:
    std::string name_;
    std::vector<int> scores_;
};

// All five special functions are there, made by the compiler: destructor, copy
// constructor, copy assignment, move constructor and move assignment.
//
// The rule in practice: a class either manages exactly one resource and does
// nothing else (rule of five, rare), or it contains such classes and has no
// special functions at all (rule of zero, everything else). If you find
// yourself writing a destructor, ask which member should have done the job.
