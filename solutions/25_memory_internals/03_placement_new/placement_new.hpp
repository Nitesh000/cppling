// placement_new: solution

#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

template <class T, std::size_t N>
class StaticVector {
public:
    StaticVector() = default;
    ~StaticVector() { clear(); }

    StaticVector(const StaticVector&) = delete;
    StaticVector& operator=(const StaticVector&) = delete;

    template <class... Args>
    T& emplace_back(Args&&... args) {
        if (size_ == N) throw std::length_error("StaticVector is full");
        T* p = std::construct_at(slot(size_), std::forward<Args>(args)...);
        // Count the element only now. If its constructor threw, we never get here, and nobody will try to destroy an
        // object that doesn't exist.
        ++size_;
        return *p;
    }

    void pop_back() {
        --size_;
        std::destroy_at(slot(size_));
    }

    void clear() {
        // Last one first, like the compiler does for local variables: later objects may refer to earlier ones.
        while (size_ > 0) pop_back();
    }

    std::size_t size() const { return size_; }
    static constexpr std::size_t capacity() { return N; }

    T& operator[](std::size_t i) { return *slot(i); }
    T* begin() { return slot(0); }
    T* end() { return slot(size_); }

private:
    T* slot(std::size_t i) { return reinterpret_cast<T*>(memory_) + i; }

    // `T memory_[N]` would create N elements at once. A byte array creates none, but its own alignment is 1, so we ask
    // for the alignment of T. An anonymous union { T elements_[N]; } is another way: it switches off the automatic
    // construction, and also works in constexpr code. The bytes have no initialiser on purpose: zeroing costs time.
    alignas(T) std::byte memory_[sizeof(T) * N];
    std::size_t size_ = 0;
};
