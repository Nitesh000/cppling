// Counts every use of the heap in the whole program. You don't need to change this file.
#pragma once

#include <cstddef>

struct HeapUse {
    std::size_t allocations = 0;
    std::size_t bytes = 0;
};

HeapUse heap_use();  // since the start of the program

// How much heap a piece of code uses.
template <class F>
HeapUse heap_use_of(F&& code) {
    const HeapUse before = heap_use();
    code();
    const HeapUse after = heap_use();
    return {after.allocations - before.allocations, after.bytes - before.bytes};
}
