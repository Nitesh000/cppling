// custom_iterator: Your own iterator
//
// Range-for, algorithms and views don't know your container. They only know
// iterators. So if your class has begin() and end() that return an iterator, it
// works with all of them. `for (T& x : c) body` is only short for
//
//     for (auto it = c.begin(), last = c.end(); it != last; ++it) { T& x = *it; body }
//
// An iterator is a small object that behaves like a pointer: *it, it->, ++it, ==.
// Every iterator also names two types: `value_type`, and `difference_type` for
// distances. The compiler checks the whole package with concepts such as
// std::forward_iterator. A forward iterator has it++ as well, which returns the
// position *before* the step, and can be created without arguments.
//
// History keeps the last N elements in a ring: when it is full, a new element
// replaces the oldest. With N = 4, after pushing A B C D E F:
//
//     slots_:   [ E ][ F ][ C ][ D ]       oldest to newest: C D E F
//                          ^ oldest_ = 2
//
// YOUR TASK: finish Iterator, begin() and end(), so that a loop visits the
// elements from the oldest to the newest. A position counts from 0 (oldest) to
// size(); slot() turns it into a place in the ring.
//
// Check it:  ./cppling check custom_iterator
// Stuck?     ./cppling hint custom_iterator

#pragma once

#include <array>
#include <cstddef>
#include <utility>

template <class T, std::size_t N>
class History {
public:
    class Iterator {
    public:
        using value_type = T;
        using difference_type = std::ptrdiff_t;

        Iterator() = default;
        Iterator(const History* history, std::size_t position) : history_(history), position_(position) {}

        const T& operator*() const {
            return history_->slot(0);  // TODO
        }

        const T* operator->() const {
            return &history_->slot(0);  // TODO
        }

        // ++it: go to the next element, return this iterator.
        Iterator& operator++() {
            return *this;  // TODO
        }

        // it++: go to the next element, return the old position.
        Iterator operator++(int) {
            return *this;  // TODO
        }

        bool operator==(const Iterator& other) const {
            return true;  // TODO
        }

    private:
        const History* history_ = nullptr;
        std::size_t position_ = 0;
    };

    void push(T value) {
        if (size_ < N) {
            slots_[(oldest_ + size_) % N] = std::move(value);
            ++size_;
        } else {
            slots_[oldest_] = std::move(value);
            oldest_ = (oldest_ + 1) % N;
        }
    }

    std::size_t size() const { return size_; }

    Iterator begin() const {
        return {};  // TODO
    }

    Iterator end() const {
        return {};  // TODO
    }

private:
    const T& slot(std::size_t position) const { return slots_[(oldest_ + position) % N]; }

    std::array<T, N> slots_{};
    std::size_t oldest_ = 0;
    std::size_t size_ = 0;
};
