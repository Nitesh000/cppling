// small_buffer: solution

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
        // Look at the size, not at where the other one lives: three elements on the heap fit into our buffer again.
        if (other.size_ > N) {
            data_ = new T[other.size_];
            capacity_ = other.size_;
        }
        std::copy_n(other.data_, other.size_, data_);
        size_ = other.size_;
    }

    SmallVector(SmallVector&& other) noexcept { take(other); }

    // `other` arrives by value, so the compiler has already chosen between copying and moving. Because it is a separate
    // object, assigning a vector to itself is harmless, and if the copy throws, *this is untouched.
    // The usual "copy and swap" is awkward here: swapping two buffers and two self-pointers has four cases.
    SmallVector& operator=(SmallVector other) noexcept {
        release();
        take(other);
        return *this;
    }

    ~SmallVector() { release(); }

    void push_back(T value) {  // by value: `v.push_back(v[0])` stays correct when the memory moves
        if (size_ == capacity_) grow();
        data_[size_++] = value;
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
    void grow() {
        T* bigger = new T[capacity_ * 2];
        std::copy_n(data_, size_, bigger);
        if (!is_small()) delete[] data_;
        data_ = bigger;
        capacity_ *= 2;
    }

    // Expects that *this owns no heap memory.
    void take(SmallVector& other) noexcept {
        if (other.is_small()) {
            data_ = buffer_;  // our own buffer, never other.data_
            capacity_ = N;
            std::copy_n(other.buffer_, other.size_, buffer_);
        } else {
            data_ = other.data_;
            capacity_ = other.capacity_;
        }
        size_ = other.size_;
        other.reset();
    }

    void release() noexcept {
        if (!is_small()) delete[] data_;
        reset();
    }

    void reset() noexcept {
        data_ = buffer_;
        size_ = 0;
        capacity_ = N;
    }

    // Moving a small vector costs up to N copies, so a big N makes moves slow and every object large. LLVM picks N so
    // that the whole object takes 64 bytes: one cache line.
    T* data_ = buffer_;
    std::size_t size_ = 0;
    std::size_t capacity_ = N;
    T buffer_[N];
};
