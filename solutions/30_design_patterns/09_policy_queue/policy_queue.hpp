// policy_queue: solution

#pragma once

#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <utility>

// Static member templates: a policy works for every item type, and nobody has
// to create an object of it.
struct DropNewest {
    template <class Items>
    static bool make_room(Items&) { return false; }
};

struct DropOldest {
    template <class Items>
    static bool make_room(Items& items) {
        if (items.empty()) return false;  // capacity 0: nothing to drop
        items.pop_front();
        return true;
    }
};

struct ThrowWhenFull {
    template <class Items>
    static bool make_room(Items&) { throw std::overflow_error("the queue is full"); }
};

// Does nothing, and the compiler removes the calls completely.
struct NoLock {
    void lock() {}
    void unlock() {}
};

template <class T, class Overflow = DropNewest, class Lock = std::mutex>
class BoundedQueue {
public:
    explicit BoundedQueue(std::size_t capacity) : capacity_(capacity) {}

    bool push(T item) {
        // scoped_lock needs nothing but lock() and unlock(), so it works with
        // every policy. And it unlocks when make_room throws.
        std::scoped_lock guard(lock_);
        if (items_.size() >= capacity_ && !Overflow::make_room(items_)) return false;
        items_.push_back(std::move(item));
        return true;
    }

    std::optional<T> pop() {
        std::scoped_lock guard(lock_);
        if (items_.empty()) return std::nullopt;
        std::optional<T> out(std::move(items_.front()));
        items_.pop_front();
        return out;
    }

    std::size_t size() const {
        std::scoped_lock guard(lock_);
        return items_.size();
    }

private:
    std::deque<T> items_;
    std::size_t capacity_;
    // Before C++20 people inherited privately from the policy to get the same
    // effect ("empty base optimisation"). You still see that in older code.
    [[no_unique_address]] mutable Lock lock_;
};

// The price: every combination is a type of its own. It is compiled again, and a
// function that takes "any BoundedQueue" has to be a template as well. If the
// choice comes from a config file, use a strategy instead.
