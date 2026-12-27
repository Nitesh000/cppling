// A document that counts its copies and moves. Don't change it.

#pragma once

#include <string>
#include <utility>
#include <vector>

class Report {
public:
    Report() = default;
    Report(const Report& o) : lines_(o.lines_) { ++copies; }
    Report(Report&& o) noexcept : lines_(std::move(o.lines_)) { ++moves; }
    Report& operator=(const Report& o) {
        lines_ = o.lines_;
        ++copies;
        return *this;
    }
    Report& operator=(Report&& o) noexcept {
        lines_ = std::move(o.lines_);
        ++moves;
        return *this;
    }

    void add(std::string line) { lines_.push_back(std::move(line)); }
    const std::vector<std::string>& lines() const { return lines_; }

    static inline int copies = 0;
    static inline int moves = 0;

private:
    std::vector<std::string> lines_;
};
