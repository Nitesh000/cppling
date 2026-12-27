// policy_queue: Pay only for what you use
//
// The queue below was written for one program: it drops new items when it is
// full, and locks a mutex for every call. Now other teams want it:
//   - audio:    drop the OLDEST item instead
//   - payments: never drop anything, throw
//   - firmware: one thread only, so please no mutex. Every byte counts
//
// Flags like `bool drop_oldest, bool use_mutex` would be checked again and again
// while the program runs, and the mutex would stay in the object. POLICY-BASED
// DESIGN decides when the program is COMPILED: each decision is a template
// parameter, a small class that does one thing.
//
//     struct Metric { static double convert(double m) { return m; } };
//     template <class Unit = Metric> class Ruler { ... Unit::convert(x) ... };
//
// The standard library does it too: the allocator of std::vector is a policy.
//
// A policy often has no data. But a member of an empty class still takes up at
// least one byte, unless you write `[[no_unique_address]] Lock lock_;`.
//
// YOUR TASK: refactor BoundedQueue, so that both template parameters are used.
//   - Overflow::make_room(items) is called ONLY when the queue is full, with
//     the std::deque of items. It returns true if there is room now for the new
//     item, false if the new item should be dropped. It may also throw
//   - Lock has lock() and unlock(). std::mutex fits as it is. Every public
//     function locks exactly once
//   - write the policies DropNewest, DropOldest, ThrowWhenFull (throws
//     std::overflow_error) and NoLock
//   - with NoLock the queue is no bigger than a std::deque and a std::size_t
//   - push returns whether the new item is in the queue
//
// Check it:  ./cppling check policy_queue
// Stuck?     ./cppling hint policy_queue

#pragma once

#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <utility>

struct DropNewest {};
struct DropOldest {};
struct ThrowWhenFull {};

struct NoLock {};

template <class T, class Overflow = DropNewest, class Lock = std::mutex>
class BoundedQueue {
public:
    explicit BoundedQueue(std::size_t capacity) : capacity_(capacity) {}

    bool push(T item) {
        std::scoped_lock guard(mutex_);
        if (items_.size() == capacity_) return false;
        items_.push_back(std::move(item));
        return true;
    }

    std::optional<T> pop() {
        std::scoped_lock guard(mutex_);
        if (items_.empty()) return std::nullopt;
        std::optional<T> out(std::move(items_.front()));
        items_.pop_front();
        return out;
    }

    std::size_t size() const {
        std::scoped_lock guard(mutex_);
        return items_.size();
    }

private:
    std::deque<T> items_;
    std::size_t capacity_;
    mutable std::mutex mutex_;
};
