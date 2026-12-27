#pragma once

#include <string>
#include <utility>

// A long document. It counts how often it is copied, so that the tests can see
// it. You don't need to understand this file yet, and you don't need to change it.
struct Report {
    std::string text;

    static inline int copies{0};

    explicit Report(std::string t) : text{std::move(t)} {}
    Report(const Report& other) : text{other.text} { ++copies; }
    Report& operator=(const Report& other) {
        text = other.text;
        ++copies;
        return *this;
    }
};
