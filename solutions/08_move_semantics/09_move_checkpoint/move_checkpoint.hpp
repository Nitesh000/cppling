// move_checkpoint: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

class Frame {
public:
    explicit Frame(std::size_t size) : pixels_(allocate(size)), size_(size) {}

    // `= default` would be nearly right: the unique_ptr becomes empty, but
    // size_ is a plain number, and moving a number copies it. The old frame
    // would claim a size it no longer has. (A std::vector<int> has no such
    // problem and would be the normal choice. Here we want to count.)
    Frame(Frame&& other) noexcept : pixels_(std::move(other.pixels_)), size_(std::exchange(other.size_, 0)) {}
    Frame& operator=(Frame&& other) noexcept {
        if (this == &other) return *this;
        pixels_ = std::move(other.pixels_);
        size_ = std::exchange(other.size_, 0);
        return *this;
    }
    // Declaring a move already removes the copies. Writing it down is clearer.
    Frame(const Frame&) = delete;
    Frame& operator=(const Frame&) = delete;

    // An expensive operation should have a name that you can search for.
    Frame clone() const {
        Frame copy(size_);
        std::copy_n(pixels_.get(), size_, copy.pixels_.get());
        return copy;
    }

    std::size_t size() const { return size_; }
    int& operator[](std::size_t i) { return pixels_[i]; }
    int operator[](std::size_t i) const { return pixels_[i]; }
    const int* data() const { return pixels_.get(); }

    static inline int allocations = 0;  // for the tests

private:
    static std::unique_ptr<int[]> allocate(std::size_t size) {
        ++allocations;
        return std::make_unique<int[]>(size);  // all zeros
    }

    std::unique_ptr<int[]> pixels_;
    std::size_t size_;
};

using Stage = std::function<Frame(Frame)>;

class Pipeline {
public:
    void add(Stage stage) { stages_.push_back(std::move(stage)); }

    // frame = f(std::move(frame)) is the typical shape of code with types that
    // can only be moved. A parameter is moved automatically when returned.
    Frame run(Frame frame) const {
        for (const auto& stage : stages_) frame = stage(std::move(frame));
        return frame;
    }

private:
    std::vector<Stage> stages_;
};

class FramePool {
public:
    Frame acquire(std::size_t size) {
        auto it = std::ranges::find(free_, size, &Frame::size);
        if (it == free_.end()) return Frame(size);
        Frame frame = std::move(*it);
        // Order doesn't matter in the pool, so close the gap with the last one
        // instead of shifting everything. Safe thanks to the self-move check.
        *it = std::move(free_.back());
        free_.pop_back();
        std::fill_n(&frame[0], frame.size(), 0);
        return frame;
    }

    void recycle(Frame frame) {
        if (frame.size() > 0) free_.push_back(std::move(frame));
    }

private:
    std::vector<Frame> free_;  // a real pool would limit how many it keeps
};

class FrameQueue {
public:
    explicit FrameQueue(std::size_t capacity) : capacity_(capacity) {}

    std::optional<Frame> push(Frame frame) {
        // Dropping the oldest is typical for live video: late pictures are
        // worthless. For orders in a shop you would refuse the new one instead.
        std::optional<Frame> dropped;
        if (frames_.size() >= capacity_) dropped = pop();
        frames_.push_back(std::move(frame));
        return dropped;
    }

    std::optional<Frame> pop() {
        if (frames_.empty()) return std::nullopt;
        std::optional<Frame> frame = std::move(frames_.front());
        frames_.pop_front();
        return frame;
    }

    std::size_t size() const { return frames_.size(); }

private:
    std::size_t capacity_;
    std::deque<Frame> frames_;
};
