// own_vector: std::vector, exception-safe
//
// A vector is three things: a pointer to raw memory, the number of elements, and the capacity.
//
//     data_ --> [ T ][ T ][ T ][ raw ][ raw ]       size 3, capacity 5
//
// When it is full, it gets a larger block, brings the elements over, destroys the old ones and frees the old block.
// The interesting question is what happens if something throws on the way. The standard promises for push_back: if it
// fails, the vector is exactly as before (the "strong guarantee").
//
//   - If elements are COPIED over and a copy fails, that is easy: destroy the new copies, free the new block. The old
//     one was never touched.
//   - If they are MOVED over and a move fails, half of the old elements are ruined. There is no way back.
//
// So a vector moves only if the move constructor promises noexcept, and otherwise copies. std::move_if_noexcept(x) makes
// this decision. Now you know why everybody tells you to write `noexcept` on your move constructors.
//
// YOUR TASK: complete Vector.
//   - No element may exist beyond size(). T needs no default constructor.
//   - emplace_back and reserve have the strong guarantee. The capacity at least doubles when emplace_back needs more.
//   - v.push_back(v[0]) works, even if the vector has to grow.
//   - Copying makes exactly the necessary copies. If a copy throws, nothing leaks. Assignment has the strong guarantee.
//   - Moving a vector takes over the block and touches no element.
//
// Useful: std::allocator<T>{}.allocate(n) and .deallocate(p, n) for raw memory, std::construct_at, std::destroy_n.
//
// Check it:  ./cppling check own_vector
// Stuck?     ./cppling hint own_vector

#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

template <class T>
class Vector {
public:
    Vector() = default;

    Vector(const Vector& other) {
        // TODO
    }
    Vector(Vector&& other) noexcept {
        // TODO
    }
    Vector& operator=(const Vector& other) {
        // TODO
        return *this;
    }
    Vector& operator=(Vector&& other) noexcept {
        // TODO
        return *this;
    }
    ~Vector() {
        // TODO
    }

    void reserve(std::size_t capacity) {
        // TODO
    }

    template <class... Args>
    T& emplace_back(Args&&... args) {
        throw std::logic_error("emplace_back isn't written yet");  // TODO
    }
    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value) { emplace_back(std::move(value)); }

    void pop_back() {
        // TODO
    }
    void clear() {
        // TODO
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    T* data() { return data_; }
    const T* data() const { return data_; }
    T& operator[](std::size_t i) { return data_[i]; }
    const T& operator[](std::size_t i) const { return data_[i]; }
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

private:
    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};
