// virtual_destructor: solution

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class Sink {
public:
    // `delete` on a Sink* calls the destructor of the REAL object only if the
    // destructor is virtual. Otherwise it is undefined behaviour. In practice
    // just ~Sink() ran: no flush, and next_ and lines_ were never freed.
    //
    // Rule: a class with virtual functions gets a public virtual destructor. (Or
    // a protected non-virtual one, if nobody should delete through the base.)
    virtual ~Sink() = default;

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
    // With `override` this line wouldn't have compiled in the old version, and
    // the bug would have been found at once.
    ~BufferedSink() override { flush(); }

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

// GCC and Clang can warn about it: -Wnon-virtual-dtor. It isn't in -Wall, so
// many projects switch it on. std::shared_ptr made by make_shared<BufferedSink>
// would delete the right object even without `virtual`, as it remembers how to.
// Don't rely on that.
