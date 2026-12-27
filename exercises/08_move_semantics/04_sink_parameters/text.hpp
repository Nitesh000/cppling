// A string that counts its copies. Don't change it.

#pragma once

#include <string>
#include <utility>

class Text {
public:
    Text() = default;
    Text(const char* s) : s_(s) {}
    Text(const Text& o) : s_(o.s_) { ++copies; }
    Text(Text&& o) noexcept : s_(std::move(o.s_)) { o.s_.clear(); }
    Text& operator=(const Text& o) {
        s_ = o.s_;
        ++copies;
        return *this;
    }
    Text& operator=(Text&& o) noexcept {
        std::swap(s_, o.s_);
        return *this;
    }

    const std::string& str() const { return s_; }
    bool operator==(const Text& o) const { return s_ == o.s_; }

    static inline int copies = 0;

private:
    std::string s_;
};
