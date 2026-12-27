// static_analysis: The compiler warned you
//
// A sanitizer needs a test that runs into the bug. Static analysis reads the
// code without running it, and the first such tool is the compiler itself.
// Teams switch on many warnings, and turn them into errors, so that nobody can
// overlook them. This exercise is compiled with, among others:
//
//     -Werror=shadow             a variable hides another one
//     -Werror=conversion         a value may not survive a conversion
//     -Werror=sign-compare       comparing signed with unsigned numbers
//     -Werror=parentheses        if (a = b), and similar suspects
//     -Werror=implicit-fallthrough    a case that runs into the next one
//     -Werror=non-virtual-dtor   a base class that can't be deleted safely
//
// Next steps in real projects: clang-tidy with its hundreds of checks, and
// CodeQL or Coverity in the CI.
//
// YOUR TASK: repair everything the compiler complains about. Behind every
// message here is a real bug, and the tests check that. So think about what was
// MEANT: a quick cast makes the compiler silent, and the bug stays.
//
// Check it:  ./cppling check static_analysis
// Stuck?     ./cppling hint static_analysis
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

enum class Level { info, warning, error };

// info: 1 point, warning: 5 points, error: 50 points
inline int points(Level level) {
    int result = 0;
    switch (level) {
        case Level::info: result = 1; break;
        case Level::warning: result = 5;
        case Level::error: result = 50; break;
    }
    return result;
}

// The largest value. The list isn't empty, but all values may be negative.
inline int largest(const std::vector<int>& values) {
    int best = values.front();
    for (int value : values) {
        if (value > best) {
            int best = value;
            (void)best;
        }
    }
    return best;
}

// Is there a customer with this number?
inline bool is_customer(const std::vector<int>& numbers, int wanted) {
    for (int number : numbers)
        if (number = wanted) return true;
    return false;
}

// True if the text has more than `limit` characters. A negative limit means:
// everything is too long.
inline bool too_long(const std::string& text, int limit) { return text.size() > limit; }

// The size of a file in whole kilobytes, rounded down. Files can be huge.
inline std::int64_t kilobytes(std::int64_t bytes) {
    int whole = bytes / 1024;
    return whole;
}

struct Sink {
    virtual void write(const std::string& line) = 0;
};

// Counts in `closed` how many files were closed.
struct FileSink : Sink {
    explicit FileSink(int& closed) : closed_(closed) {}
    ~FileSink() { ++closed_; }
    void write(const std::string&) override {}

private:
    int& closed_;
};

inline std::unique_ptr<Sink> open_file(int& closed) { return std::make_unique<FileSink>(closed); }
