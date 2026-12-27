// checkpoint_own_deque: Checkpoint: a deque that std::ranges loves
//
// The last container of the chapter combines all of it: raw memory, exception safety, copying and moving. New are
// ITERATORS, so that every algorithm of the standard library works with your container.
//
// A deque ("double-ended queue") grows at both ends. Yours is a RING BUFFER: one block, and a position for the first
// element. Elements that run over the end continue at the beginning:
//
//     push_back 1, 2, 3, then push_front 0:           [ 1 ][ 2 ][ 3 ][   ][   ][   ][   ][ 0 ]
//                                                                                          ^ first_ = 7, size_ = 4
//     element i is in slot (first_ + i) % capacity
//
// An iterator here is a pointer to the deque and an index. For std::ranges::sort it must be a RANDOM ACCESS iterator, which
// can jump: it + n, it - n, it += n, a - b, it[n], and comparisons with < and ==. The compiler can check that you
// forgot nothing: static_assert(std::random_access_iterator<...>).
//
// YOUR TASK:
//   1. push_back, push_front, pop_back, pop_front, operator[], clear. Memory beyond the elements stays raw. When it is full,
//      the block at least doubles. If creating an element throws, the deque is unchanged. d.push_back(d[0]) works.
//      You may rely on T having a move constructor that doesn't throw.
//   2. Copy and move, constructors and assignments, and the destructor.
//   3. Iterator<Const>, complete. Iterator<false> gives T&, Iterator<true> gives const T&. An iterator converts to a const
//      iterator. (The declarations below are only the beginning.) Don't forget `it++` and `n + it`.
//   4. operator== compares the elements, not where they are stored.
//
// Check it:  ./cppling check checkpoint_own_deque
// Stuck?     ./cppling hint checkpoint_own_deque

#pragma once

#include <compare>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

template <class T>
class Deque {
    static_assert(std::is_nothrow_move_constructible_v<T>);

public:
    template <bool Const>
    class Iterator {
    public:
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using reference = std::conditional_t<Const, const T&, T&>;
        using pointer = std::conditional_t<Const, const T*, T*>;
        using iterator_category = std::random_access_iterator_tag;

        Iterator() = default;

        reference operator*() const { return (*deque_)[index_]; }
        Iterator& operator++() {
            ++index_;
            return *this;
        }
        bool operator==(const Iterator& other) const { return index_ == other.index_; }
        // TODO: the rest

    private:
        friend class Deque;
        using Owner = std::conditional_t<Const, const Deque, Deque>;
        Iterator(Owner* deque, std::size_t index) : deque_(deque), index_(index) {}

        Owner* deque_ = nullptr;
        std::size_t index_ = 0;
    };
    using iterator = Iterator<false>;
    using const_iterator = Iterator<true>;
    using value_type = T;
    using reference = T&;
    using const_reference = const T&;
    using size_type = std::size_t;

    Deque() = default;
    Deque(std::initializer_list<T> values) {
        for (const T& v : values) push_back(v);
    }
    // TODO: copy, move, destructor

    template <class... Args>
    T& emplace_back(Args&&... args) {
        throw std::logic_error("emplace_back isn't written yet");  // TODO
    }
    template <class... Args>
    T& emplace_front(Args&&... args) {
        throw std::logic_error("emplace_front isn't written yet");  // TODO
    }
    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value) { emplace_back(std::move(value)); }
    void push_front(const T& value) { emplace_front(value); }
    void push_front(T&& value) { emplace_front(std::move(value)); }

    void pop_back() {
        // TODO
    }
    void pop_front() {
        // TODO
    }
    void clear() {
        // TODO
    }

    T& operator[](std::size_t i) { return slots_[i]; }              // TODO
    const T& operator[](std::size_t i) const { return slots_[i]; }  // TODO
    T& front() { return (*this)[0]; }
    T& back() { return (*this)[size_ - 1]; }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    iterator begin() { return {this, 0}; }
    iterator end() { return {this, size_}; }
    const_iterator begin() const { return {this, 0}; }
    const_iterator end() const { return {this, size_}; }

    friend bool operator==(const Deque& a, const Deque& b) {
        return false;  // TODO
    }

private:
    T* slots_ = nullptr;
    std::size_t capacity_ = 0;
    std::size_t first_ = 0;
    std::size_t size_ = 0;
};
