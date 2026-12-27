// stack_and_heap: Who cleans up?
//
// Ordinary variables live on the "stack". They disappear by themselves at the
// closing brace `}` of their block. Sometimes a value must live longer than that,
// or its size is known only while the program runs. Then you ask for memory on
// the "heap":
//
//     int* one = new int(5);        // one int with the value 5
//     delete one;                   // give it back
//
//     int* many = new int[count];   // `count` ints in a row: many[0], many[1]...
//     delete[] many;                // with [] because new had []
//
//     stack                     heap
//     [ many ] ---------------> [ 0 | 1 | 2 | ... ]
//     gone at the }             stays until delete[]
//
// Every `new` needs exactly one `delete`. None is a memory leak, two are a
// crash. This is so easy to get wrong that modern programs hardly ever write
// `new`: std::vector does it for you, and the next chapter shows more helpers.
// But you will read such code, and here you find out what a vector does inside.
//
// YOUR TASK: write the four functions with new and delete. `Box` (in box.hpp)
// holds a number, and counts how many boxes exist.
//
// Check it:  ./cppling check stack_and_heap
// Stuck?     ./cppling hint stack_and_heap

#pragma once

#include <cstddef>

#include "box.hpp"

// Creates a box with this value on the heap. The caller has to destroy it.
inline Box* make_box(int value) {
    // TODO
    return value == 0 ? nullptr : nullptr;
}

// Destroys a box from make_box, and sets the caller's pointer to nullptr, so
// that nobody uses it by accident. (`Box*&` is a reference to a pointer.)
inline void destroy_box(Box*& box) {
    // TODO
    if (box != nullptr) box->value = 0;
}

// Creates `count` boxes in a row, with the values 1, 2, 3 and so on. The caller
// has to delete[] them.
inline Box* make_row(std::size_t count) {
    // TODO
    return count == 0 ? nullptr : nullptr;
}

// Replaces a row by a longer one: returns a new row of `new_size` boxes that
// starts with the values of the old one. The extra boxes have the value 0. The
// old row is destroyed. new_size is never smaller than old_size.
inline Box* grow_row(Box* old_row, std::size_t old_size, std::size_t new_size) {
    // TODO
    return new_size > old_size ? nullptr : old_row;
}
