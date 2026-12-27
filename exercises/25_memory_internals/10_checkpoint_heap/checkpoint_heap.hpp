// checkpoint_heap: Checkpoint: write your own malloc
//
// Time to combine the chapter. A general heap must serve requests of any size, given back in any order. Yours manages
// one fixed piece of memory, like malloc on a microcontroller. The memory is always completely divided into BLOCKS.
// Each has a small header in front of the bytes that the user gets:
//
//     [H|used 64][H|free 32][H|used 16][H|free 800                    ]
//        ^ allocate returned this address; the header is right in front of it
//
// Taking memory: walk over the blocks and use the first free one that is large enough ("first fit"). If much of it would
// be left over, SPLIT it: the rest becomes a new free block.
//
// Giving back: find the header, mark the block as free. Then MERGE it with free neighbours on both sides. Without that,
// the heap crumbles into tiny pieces: plenty of free bytes, but no room for anything large ("fragmentation").
//
// The next block is easy to find: its header starts behind the bytes of this one. For the block before, store a pointer
// in the header.
//
// YOUR TASK: write class Heap.
//   1. The constructor turns the memory into one free block. `memory` may start at any address and have any size. Skip a
//      few bytes to reach an aligned address. If there is no room for even a header, the heap simply has no blocks.
//   2. allocate(size) returns an address divisible by 16 with room for at least `size` bytes, or nullptr if no block
//      fits. Round sizes up to a multiple of 16. A size of 0 counts as 1.
//      Split if the rest has room for a header and at least 16 bytes.
//   3. deallocate(p) frees and merges. nullptr is allowed.
//   4. stats() walks over the blocks and reports what it sees.
//   5. HeapResource lets every std::pmr container use your heap. do_allocate throws std::bad_alloc if there is no room,
//      or if the alignment is above 16.
//
// Each operation may take time proportional to the number of blocks. Don't use new, malloc or containers inside Heap:
// everything it knows must be in the memory it manages.
//
// Check it:  ./cppling check checkpoint_heap
// Stuck?     ./cppling hint checkpoint_heap

#pragma once

#include <cstddef>
#include <memory_resource>
#include <span>

class Heap {
public:
    static constexpr std::size_t alignment = 16;

    struct Stats {
        std::size_t used_blocks = 0;
        std::size_t free_blocks = 0;
        std::size_t used_bytes = 0;     // without headers
        std::size_t free_bytes = 0;     // without headers
        std::size_t largest_free = 0;   // the biggest request that would succeed now
    };

    explicit Heap(std::span<std::byte> memory) {
        // TODO
    }
    Heap(const Heap&) = delete;
    Heap& operator=(const Heap&) = delete;

    void* allocate(std::size_t size) {
        return nullptr;  // TODO
    }

    void deallocate(void* p) {
        // TODO
    }

    Stats stats() const {
        return {};  // TODO
    }

private:
    struct alignas(alignment) Block {
        std::size_t size = 0;       // of the bytes behind the header
        Block* previous = nullptr;  // the block in front of this one in memory
        bool free = true;
    };

    // TODO: your members and helpers
};

class HeapResource : public std::pmr::memory_resource {
public:
    explicit HeapResource(Heap& heap) : heap_(&heap) {}

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        return std::pmr::new_delete_resource()->allocate(bytes, alignment);  // TODO: use heap_
    }
    void do_deallocate(void* p, std::size_t bytes, std::size_t alignment) override {
        std::pmr::new_delete_resource()->deallocate(p, bytes, alignment);  // TODO: use heap_
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override { return this == &other; }

    [[maybe_unused]] Heap* heap_;
};
