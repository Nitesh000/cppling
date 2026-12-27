// stack_and_heap: solution

#pragma once

#include <cstddef>

#include "box.hpp"

inline Box* make_box(int value) {
    // `Box box(value); return &box;` would return the address of a variable
    // that dies at the closing brace. A box from new outlives the function.
    return new Box(value);
}

inline void destroy_box(Box*& box) {
    delete box;  // deleting nullptr is allowed and does nothing: no `if` needed
    // delete doesn't change the pointer, it still holds the old address. Setting
    // it to nullptr turns a later mistake into one that is easy to find.
    box = nullptr;
}

inline Box* make_row(std::size_t count) {
    Box* row = new Box[count];
    for (std::size_t i = 0; i < count; ++i) row[i].value = static_cast<int>(i) + 1;
    return row;
}

inline Box* grow_row(Box* old_row, std::size_t old_size, std::size_t new_size) {
    // Memory can't be stretched, because something else may live right behind
    // it. So: get more, copy, give the old one back. In this order!
    Box* new_row = new Box[new_size];
    for (std::size_t i = 0; i < old_size; ++i) new_row[i] = old_row[i];
    delete[] old_row;  // delete without [] would be undefined behaviour
    return new_row;
}

// This is what std::vector does in push_back when it is full, and the reason why
// old pointers into a vector become invalid. It doubles its size (or nearly), so
// that this work happens rarely.
//
// In real code, write std::vector and std::unique_ptr instead (C++ Core
// Guidelines, R.11: avoid calling new and delete explicitly).
