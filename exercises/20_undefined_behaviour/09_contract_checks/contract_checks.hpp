// contract_checks: Say what you expect
//
// Two kinds of trouble need two kinds of answers. A missing file or a typo by
// the user is an ERROR: the program must handle it. Calling pop() on an empty
// queue is a BUG in the calling code, and nobody can handle that sensibly. The
// best answer is to stop, loudly and at once, before the damage spreads.
//
// Such rules are called contracts:
//     precondition    what the caller must guarantee       expects(...)
//     postcondition   what the function guarantees         ensures(...)
//
// The macro assert() does the same in debug builds. Here we build something
// better: it knows who called, and the program decides what happens. It uses
//
//     void log(std::string text, std::source_location where = std::source_location::current());
//
// As a DEFAULT ARGUMENT, current() means the line of the caller. (C++26 brings
// contracts into the language. The ideas are the same.)
//
// YOUR TASK:
// 1. expects and ensures: if the condition is false, call the handler with a
//    Violation. If the handler comes back, the program goes on.
// 2. BoundedQueue: check the contracts in the comments, before any damage is
//    done. A violation must report the line of the CALLER of push, pop, ...
//
// Check it:  ./cppling check contract_checks
// Stuck?     ./cppling hint contract_checks
#pragma once

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <source_location>
#include <string>
#include <vector>

struct Violation {
    std::string kind;  // "precondition" or "postcondition"
    std::string rule;  // the text, such as "the queue isn't empty"
    std::source_location where;
};

using ViolationHandler = void (*)(const Violation&);

[[noreturn]] inline void print_and_abort(const Violation& v) {
    std::fprintf(stderr, "%s:%u: %s violated: %s\n", v.where.file_name(), static_cast<unsigned>(v.where.line()),
                 v.kind.c_str(), v.rule.c_str());
    std::abort();
}

// Tests and servers can install another one.
inline ViolationHandler violation_handler = print_and_abort;

inline void expects(bool condition, const char* rule) {
    // TODO
    (void)condition;
    (void)rule;
}

inline void ensures(bool condition, const char* rule) {
    // TODO
    (void)condition;
    (void)rule;
}

// First in, first out, with a fixed capacity. A ring in a vector.
class BoundedQueue {
public:
    // Precondition "the capacity is positive"
    explicit BoundedQueue(std::size_t capacity) : slots_(capacity) {}

    std::size_t size() const { return size_; }
    bool full() const { return size_ == slots_.size(); }

    // Precondition "the queue isn't full"
    // Postcondition "the queue has grown by one"
    void push(int value) {
        slots_[(first_ + size_) % slots_.size()] = value;
        ++size_;
    }

    // Precondition "the queue isn't empty"
    int pop() {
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
