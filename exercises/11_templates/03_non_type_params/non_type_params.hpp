// non_type_params: Numbers as template parameters
//
// A template parameter doesn't have to be a type. It can be a value that is
// known at compile time, as in `std::array<int, 3>`:
//
//     template <int Max>
//     class Dice {
//         static_assert(Max > 0, "a die needs a side");
//     public:
//         static constexpr int sides = Max;
//     };
//
//     Dice<6> d;      // Dice<6> and Dice<20> are two different types
//
// The compiler can also find out such a value by itself, for example the length
// of an array: `template <int N> void f(const char (&text)[N])`.
//
// A ring buffer keeps the last N values in a fixed block of memory. When it is
// full, a new value replaces the oldest one. Sound cards, network drivers and
// "last 100 log lines" work like this, often where memory must not be allocated.
//
//     push 1 2 3        [1][2][3]     oldest is 1
//     push 4            [4][2][3]     oldest is 2
//                           ^ the next value goes here
//
// YOUR TASK: complete RingBuffer<T, N>, where N is the number of values.
//   - The values are stored inside of the object: use std::array, not a vector.
//   - capacity is N. A buffer with N = 0 should not compile (static_assert).
//   - push adds a value, size counts the values that are in there.
//   - buffer[0] is the oldest value, buffer[size() - 1] the newest. An index
//     that is too large throws std::out_of_range.
//   - Then write the function template `last_of`: it takes a normal array such
//     as `int a[5]` and returns a RingBuffer that has room for all its elements
//     and contains them. The caller writes no numbers: `auto r = last_of(a);`
//
// Check it:  ./cppling check non_type_params
// Stuck?     ./cppling hint non_type_params

#pragma once

#include <array>
#include <cstddef>
#include <stdexcept>

template <typename T, std::size_t N>
class RingBuffer {
public:
    static constexpr std::size_t capacity = 0;  // TODO

    void push(const T& value) {
        (void)value;  // TODO
    }

    std::size_t size() const { return 0; }  // TODO

    const T& operator[](std::size_t index) const {
        (void)index;  // TODO
        throw std::logic_error("operator[]: not written yet");
    }

private:
    // TODO: the values, and what you need to find the oldest one
};

// TODO: last_of
