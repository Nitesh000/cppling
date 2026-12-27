// small_buffer: Small lists stay at home
//
// Most lists in real programs are short. For three numbers, a trip to the heap costs far more than the work itself. The
// SMALL BUFFER OPTIMISATION keeps a few elements inside the object and uses the heap only when there are more. LLVM
// has it as SmallVector, Boost as small_vector, and std::string does the same with short texts.
//
//     small:  data_ --+             big:  data_ ------> heap: [1][2][3][4][5][6][..][..]
//             size_ 3 |                   size_ 6
//             [1][2][3][ ] <- buffer_     [ ][ ][ ][ ]  (not used)
//
// Here data_ always points to the elements, wherever they are, so reading an element needs no `if`. The price: the
// object may point into ITSELF. If you copy or move it member by member, the new object points into the old one.
//
// YOUR TASK: complete SmallVector. T is always a simple type (trivially copyable), so std::copy_n and std::memcpy are
// enough and nothing needs a destructor call.
//   - push_back: the first N elements go into the buffer. After that, at least double the capacity each time.
//   - Copy constructor: an independent copy. It uses the buffer if the elements fit, even if the original is on the heap.
//   - Move constructor: takes over heap memory without copying it. Buffered elements have to be copied. The moved-from
//     vector is empty and usable afterwards.
//   - One operator= for both cases, and the destructor.
//
// Check it:  ./cppling check small_buffer
// Stuck?     ./cppling hint small_buffer

#pragma once

#include <algorithm>
#include <cstddef>
#include <type_traits>
#include <utility>

template <class T, std::size_t N>
class SmallVector {
    static_assert(std::is_trivially_copyable_v<T> && N > 0);

public:
    SmallVector() = default;

    SmallVector(const SmallVector& other) {
        // TODO
    }

    SmallVector(SmallVector&& other) noexcept {
        // TODO
    }

    SmallVector& operator=(SmallVector other) noexcept {
        // TODO: `other` is already a copy, or was moved from. Take its contents.
        return *this;
    }

    ~SmallVector() {
        // TODO
    }

    void push_back(T value) {
        // TODO
    }

    bool is_small() const { return data_ == buffer_; }
    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }

    T* data() { return data_; }
    const T* data() const { return data_; }
    T& operator[](std::size_t i) { return data_[i]; }
    const T& operator[](std::size_t i) const { return data_[i]; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

private:
    T* data_ = buffer_;
    std::size_t size_ = 0;
    std::size_t capacity_ = N;
    T buffer_[N];
};
