// non_type_params: solution

#pragma once

#include <array>
#include <cstddef>
#include <stdexcept>

template <typename T, std::size_t N>
class RingBuffer {
    // Without this, N = 0 leads to a division by zero in push. Better a clear
    // message while compiling than a crash while running.
    static_assert(N > 0, "a RingBuffer needs room for at least one value");

public:
    static constexpr std::size_t capacity = N;

    void push(const T& value) {
        values_[next_] = value;
        next_ = (next_ + 1) % N;  // for a power of two, this becomes a single fast instruction
        if (size_ < N) ++size_;
    }

    std::size_t size() const { return size_; }

    const T& operator[](std::size_t index) const {
        if (index >= size_) throw std::out_of_range("RingBuffer: no value at this position");
        // The oldest value is size_ steps behind next_. Adding N first keeps
        // the unsigned number from going below zero.
        return values_[(next_ + N - size_ + index) % N];
    }

private:
    // std::array creates all N values at once, so T needs a default
    // constructor. Containers without this limit use raw memory: you will
    // meet that in the chapter about memory.
    std::array<T, N> values_{};
    std::size_t next_ = 0;
    std::size_t size_ = 0;
};

// `const T (&array)[N]` is a reference to an array with N elements. Passing
// `const T* array` would lose the length.
template <typename T, std::size_t N>
RingBuffer<T, N> last_of(const T (&array)[N]) {
    RingBuffer<T, N> buffer;
    for (const T& value : array) buffer.push(value);
    return buffer;
}
