// virtual_destructor: Bug hunt: the last words get lost
//
// A program writes its log through an interface, so it can send the lines to a
// file, to the network, or, in this exercise, into a string. BufferedSink
// collects lines and passes them on in bigger portions, as that is faster.
//
// Users complain: the end of the log is always missing, just the part that would
// explain the crash. And the memory use of the program grows and grows. The
// author of BufferedSink swears that its destructor writes the rest. It does!
//
//     std::unique_ptr<Sink> ──► [ Sink part | BufferedSink part: lines_ ]
//            │
//            └─ on destruction: `delete` on a Sink*
//
// YOUR TASK: find out why the rest is lost and fix it with a small change. The
// sanitizer's report and the tests both point at the same mistake. Don't change
// how BufferedSink collects lines.
//
// Check it:  ./cppling check virtual_destructor
// Stuck?     ./cppling hint virtual_destructor

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class Sink {
public:
    virtual void write(const std::string& line) = 0;
};

// Writes each line into a string that belongs to somebody else.
class StringSink : public Sink {
public:
    explicit StringSink(std::string& target) : target_(target) {}
    void write(const std::string& line) override { target_ += line + "\n"; }

private:
    std::string& target_;
};

// Collects `size` lines before it passes them on, and the rest at the end.
class BufferedSink : public Sink {
public:
    BufferedSink(std::unique_ptr<Sink> next, std::size_t size) : next_(std::move(next)), size_(size) {}
    ~BufferedSink() { flush(); }

    void write(const std::string& line) override {
        lines_.push_back(line);
        if (lines_.size() >= size_) flush();
    }

    void flush() {
        for (const auto& l : lines_) next_->write(l);
        lines_.clear();
    }

private:
    std::unique_ptr<Sink> next_;
    std::size_t size_;
    std::vector<std::string> lines_;
};
