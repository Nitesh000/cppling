// custom_iterator: solution

#pragma once

#include <array>
#include <cstddef>
#include <utility>

template <class T, std::size_t N>
class History {
public:
    class Iterator {
    public:
        // Older code also defines `pointer`, `reference` and `iterator_category`.
        // C++20 works the first two out itself. Add `iterator_category` if your
        // iterator should be used with the old algorithms, such as std::accumulate.
        using value_type = T;
        using difference_type = std::ptrdiff_t;

        Iterator() = default;
        Iterator(const History* history, std::size_t position) : history_(history), position_(position) {}

        // Both return access to the element, not a copy. The rest of the ring's
        // arithmetic stays in slot(), in one place.
        const T& operator*() const { return history_->slot(position_); }
        const T* operator->() const { return &**this; }

        Iterator& operator++() {
            ++position_;
            return *this;
        }

        // The usual way to write it: copy, step, return the copy. It costs a copy
        // of the iterator, which is why people write ++it when the old one isn't needed.
        Iterator operator++(int) {
            Iterator old = *this;
            ++*this;
            return old;
        }

        // Comparing all members is right here, so the compiler can write it. It
        // also writes != for us.
        bool operator==(const Iterator&) const = default;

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

    // We store a position and not a pointer to a slot. In a full ring the first
    // slot and the one after the last are the same, so with pointers begin() would
    // equal end() and a full history would look empty.
    Iterator begin() const { return {this, 0}; }
    Iterator end() const { return {this, size_}; }

private:
    const T& slot(std::size_t position) const { return slots_[(oldest_ + position) % N]; }

    std::array<T, N> slots_{};
    std::size_t oldest_ = 0;
    std::size_t size_ = 0;
};
