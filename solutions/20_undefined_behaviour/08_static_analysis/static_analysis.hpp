// static_analysis: solution
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

enum class Level { info, warning, error };

// The missing break. With `return` there is nothing to forget. When you do want
// to run into the next case, write [[fallthrough]]; and everybody knows.
// No `default:` on purpose: with -Wswitch the compiler then tells you about
// every switch that needs a new case, when somebody adds a Level.
inline int points(Level level) {
    switch (level) {
        case Level::info: return 1;
        case Level::warning: return 5;
        case Level::error: return 50;
    }
    std::unreachable();
}

// `int best = value;` was a second variable. The loop never changed the first.
inline int largest(const std::vector<int>& values) {
    int best = values.front();
    for (int value : values)
        if (value > best) best = value;
    return best;
}

// = instead of ==. A `const int number` would have caught it, too.
inline bool is_customer(const std::vector<int>& numbers, int wanted) {
    for (const int number : numbers)
        if (number == wanted) return true;
    return false;
}

// When an int meets an unsigned size, -1 becomes an enormous number. The
// functions std::cmp_* (C++20) compare what you see. The tempting
// static_cast<std::size_t>(limit) would only have hidden the bug.
inline bool too_long(const std::string& text, int limit) { return std::cmp_greater(text.size(), limit); }

// An int ends at about 2 billion, which are 2 terabytes in kilobytes.
inline std::int64_t kilobytes(std::int64_t bytes) { return bytes / 1024; }

// Deleting a FileSink through a Sink* is undefined behaviour without this line.
// Here it would have forgotten to close the file.
struct Sink {
    virtual ~Sink() = default;
    virtual void write(const std::string& line) = 0;
};

struct FileSink : Sink {
    explicit FileSink(int& closed) : closed_(closed) {}
    ~FileSink() override { ++closed_; }
    void write(const std::string&) override {}

private:
    int& closed_;
};

inline std::unique_ptr<Sink> open_file(int& closed) { return std::make_unique<FileSink>(closed); }
