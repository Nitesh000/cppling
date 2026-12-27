// A box with a number in it. It counts how many boxes exist, so that the tests
// can see forgotten ones. You don't need to change this file.
#pragma once

struct Box {
    int value = 0;

    inline static int alive = 0;

    Box() { ++alive; }
    explicit Box(int v) : value(v) { ++alive; }
    Box(const Box& other) : value(other.value) { ++alive; }
    Box& operator=(const Box& other) = default;
    ~Box() { --alive; }  // runs when a box is destroyed
};
