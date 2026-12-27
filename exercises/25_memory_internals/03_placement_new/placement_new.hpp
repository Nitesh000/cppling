// placement_new: Objects in raw memory
//
// `new Dog("Rex")` does two things: it gets memory, then it runs the constructor in it. `delete` undoes both, in the
// opposite order. Containers must separate the two steps: a std::vector has room for elements that don't exist yet.
//
//     alignas(Dog) std::byte memory[sizeof(Dog)];                     // room for a Dog, but no Dog
//     Dog* rex = std::construct_at(reinterpret_cast<Dog*>(memory), "Rex");   // now there is one
//     std::destroy_at(rex);                                           // the Dog is gone, the memory stays
//
// std::construct_at is the modern spelling of "placement new": `new (memory) Dog("Rex")`.
//
// A StaticVector<T, 4> keeps up to four elements inside itself. It never touches the heap, so it is popular in games,
// trading systems and embedded devices. (C++26 has it as std::inplace_vector.)
//
//     memory: [ T ][ T ][ raw ][ raw ]      size() == 2
//
// YOUR TASK: complete StaticVector.
//   - An empty StaticVector has created no T at all. T may even lack a default constructor.
//   - emplace_back(args...) creates an element directly in the memory and returns it. If the vector is full, it throws
//     std::length_error. If the constructor of T throws, the vector stays as it was.
//   - pop_back, clear and the destructor destroy elements, the last one first.
//   - The memory must be aligned for T.
//
// Check it:  ./cppling check placement_new
// Stuck?     ./cppling hint placement_new

#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

template <class T, std::size_t N>
class StaticVector {
public:
    StaticVector() = default;
    ~StaticVector() {
        // TODO
    }

    // Copying is a nice extra exercise, but not needed here.
    StaticVector(const StaticVector&) = delete;
    StaticVector& operator=(const StaticVector&) = delete;

    template <class... Args>
    T& emplace_back(Args&&... args) {
        throw std::logic_error("emplace_back isn't written yet");  // TODO
    }

    void pop_back() {
        // TODO
    }

    void clear() {
        // TODO
    }

    std::size_t size() const { return size_; }
    static constexpr std::size_t capacity() { return N; }

    T& operator[](std::size_t i) { return *slot(i); }
    T* begin() { return slot(0); }
    T* end() { return slot(size_); }

private:
    T* slot(std::size_t i) { return reinterpret_cast<T*>(memory_) + i; }

    std::byte memory_[sizeof(T)];  // TODO: room for N elements
    std::size_t size_ = 0;
};
