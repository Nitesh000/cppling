// contract_checks: solution
#pragma once

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <source_location>
#include <string>
#include <vector>

struct Violation {
    std::string kind;
    std::string rule;
    std::source_location where;
};

using ViolationHandler = void (*)(const Violation&);

// Stopping is the right default in production too: a program that knows it is
// broken shouldn't write to the database any more. The core dump shows why.
[[noreturn]] inline void print_and_abort(const Violation& v) {
    std::fprintf(stderr, "%s:%u: %s violated: %s\n", v.where.file_name(), static_cast<unsigned>(v.where.line()),
                 v.kind.c_str(), v.rule.c_str());
    std::abort();
}

inline ViolationHandler violation_handler = print_and_abort;

// The rule is a `const char*`: when the condition is true, nothing is allocated.
// The whole check is one comparison, so it can stay on in release builds.
inline void expects(bool condition, const char* rule, std::source_location where = std::source_location::current()) {
    if (!condition) violation_handler({"precondition", rule, where});
}

inline void ensures(bool condition, const char* rule, std::source_location where = std::source_location::current()) {
    if (!condition) violation_handler({"postcondition", rule, where});
}

class BoundedQueue {
    using Where = std::source_location;

public:
    // A broken precondition is the caller's bug, so we report the caller's line.
    // For that, `where` has to travel through every function in between.
    explicit BoundedQueue(std::size_t capacity, Where where = Where::current()) : slots_(capacity) {
        expects(capacity > 0, "the capacity is positive", where);
    }

    std::size_t size() const { return size_; }
    bool full() const { return size_ == slots_.size(); }

    void push(int value, Where where = Where::current()) {
        expects(!full(), "the queue isn't full", where);
        const std::size_t before = size_;
        slots_[(first_ + size_) % slots_.size()] = value;
        ++size_;
        // Here it is obvious. Postconditions pay off in long functions, and
        // they tell the reader what to rely on.
        ensures(size_ == before + 1, "the queue has grown by one", where);
    }

    int pop(Where where = Where::current()) {
        expects(size_ > 0, "the queue isn't empty", where);
        int value = slots_[first_];
        first_ = (first_ + 1) % slots_.size();
        --size_;
        return value;
    }

private:
    std::vector<int> slots_;
    std::size_t first_ = 0;
    std::size_t size_ = 0;
};
