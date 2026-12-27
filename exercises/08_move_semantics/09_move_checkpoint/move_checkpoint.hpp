// move_checkpoint: Checkpoint: the video pipeline
//
// Checkpoint! A camera makes 60 big pictures per second. A program that copies
// them is lost, and one that asks for new memory for each is slow. You build a
// pipeline in which every Frame is only handed on:
//
//     FramePool ──acquire──► Frame ──► stage 1 ──► stage 2 ──► FrameQueue
//        ▲                                                          │
//        └──────────────────────── recycle ◄────────────────────────┘
//
// YOUR TASK:
//   1. Frame can be moved, but not copied by accident: no copy functions. Who
//      really wants a copy calls clone(). A moved-from frame has size 0.
//   2. Pipeline::add stores a stage. Pipeline::run sends a frame through all
//      stages in the order they were added and returns the result. No clones and
//      no allocations.
//   3. FramePool::acquire(size) returns a frame that is all zeros. If a recycled
//      frame of exactly this size is waiting, use it instead of allocating.
//      recycle takes a frame back. An empty (moved-from) frame is ignored.
//   4. FrameQueue is first in, first out, and holds at most `capacity` frames.
//      When it is full, push drops the OLDEST frame and returns it to the
//      caller, who can recycle it. Otherwise push returns std::nullopt. pop
//      returns std::nullopt if the queue is empty.
//
// Allocate pixels only with `allocate`, which counts for the tests. std::deque
// from <deque> is a good basis for the queue: push_back, front, pop_front.
//
// Check it:  ./cppling check move_checkpoint
// Stuck?     ./cppling hint move_checkpoint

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

    // TODO: moves, and no copies

    Frame clone() const {
        // TODO
        return Frame(0);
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
    void add(Stage stage) {
        // TODO
        (void)stage;
    }

    Frame run(Frame frame) const {
        // TODO
        return frame;
    }
};

class FramePool {
public:
    Frame acquire(std::size_t size) {
        // TODO
        return Frame(size);
    }

    void recycle(Frame frame) {
        // TODO
        (void)frame;
    }
};

class FrameQueue {
public:
    explicit FrameQueue(std::size_t capacity) : capacity_(capacity) {}

    std::optional<Frame> push(Frame frame) {
        // TODO
        (void)frame;
        return std::nullopt;
    }

    std::optional<Frame> pop() {
        // TODO
        return std::nullopt;
    }

    std::size_t size() const { return 0; }  // TODO

private:
    std::size_t capacity_;  // at least 1
};
