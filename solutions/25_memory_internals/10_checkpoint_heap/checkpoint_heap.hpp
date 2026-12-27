// checkpoint_heap: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>
#include <memory_resource>
#include <new>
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
        void* start = memory.data();
        std::size_t space = memory.size();
        // std::align moves `start` forward and shrinks `space`. It returns nullptr if the size doesn't fit behind that.
        if (!start || !std::align(alignment, sizeof(Block) + alignment, start, space)) return;
        space -= space % alignment;  // all sizes are multiples of 16, so every header is aligned automatically
        first_ = std::construct_at(static_cast<Block*>(start), space - sizeof(Block), nullptr, true);
        end_ = static_cast<std::byte*>(start) + space;
    }
    Heap(const Heap&) = delete;
    Heap& operator=(const Heap&) = delete;

    void* allocate(std::size_t size) {
        // Refuse huge sizes before rounding up, or the rounding wraps around to 0.
        if (size > static_cast<std::size_t>(end_ - reinterpret_cast<std::byte*>(first_))) return nullptr;
        size = (std::max<std::size_t>(size, 1) + alignment - 1) & ~(alignment - 1);

        for (Block* b = first_; b; b = next(b)) {
            if (!b->free || b->size < size) continue;
            split(b, size);
            b->free = false;
            return b + 1;  // one Block further: right behind the header
        }
        return nullptr;
    }

    void deallocate(void* p) {
        if (!p) return;
        Block* b = static_cast<Block*>(p) - 1;
        b->free = true;
        // Because this happens every time, two free blocks are never neighbours. One look to each side is enough.
        if (Block* n = next(b); n && n->free) swallow_next(b);
        if (b->previous && b->previous->free) swallow_next(b->previous);
    }

    Stats stats() const {
        Stats s;
        for (Block* b = first_; b; b = next(b)) {
            if (b->free) {
                ++s.free_blocks;
                s.free_bytes += b->size;
                s.largest_free = std::max(s.largest_free, b->size);
            } else {
                ++s.used_blocks;
                s.used_bytes += b->size;
            }
        }
        return s;
    }

private:
    struct alignas(alignment) Block {
        std::size_t size = 0;       // of the bytes behind the header
        Block* previous = nullptr;  // the block in front of this one in memory
        bool free = true;
    };

    static std::byte* payload(Block* b) { return reinterpret_cast<std::byte*>(b + 1); }

    Block* next(Block* b) const {
        std::byte* p = payload(b) + b->size;
        return p == end_ ? nullptr : reinterpret_cast<Block*>(p);
    }

    // Keeps `size` bytes in b. The rest becomes a new free block, if it is worth it.
    void split(Block* b, std::size_t size) {
        if (b->size - size < sizeof(Block) + alignment) return;
        Block* after = next(b);
        Block* rest = std::construct_at(reinterpret_cast<Block*>(payload(b) + size), b->size - size - sizeof(Block), b, true);
        b->size = size;
        if (after) after->previous = rest;  // easy to forget: the block behind has a new neighbour
    }

    void swallow_next(Block* b) {
        Block* n = next(b);
        b->size += sizeof(Block) + n->size;
        if (Block* after = next(b)) after->previous = b;
    }

    // What real allocators do on top: they keep free blocks in lists by size, so they needn't walk over all blocks. They
    // hide the `free` flag in the unused low bits of `size`, and store `previous` only in free blocks, which shrinks the
    // header to 8 bytes. And they give each thread a cache of its own. Look at mimalloc or jemalloc.
    Block* first_ = nullptr;
    std::byte* end_ = nullptr;
};

class HeapResource : public std::pmr::memory_resource {
public:
    explicit HeapResource(Heap& heap) : heap_(&heap) {}

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        // A memory resource must throw, never return nullptr: the containers don't check.
        void* p = alignment <= Heap::alignment ? heap_->allocate(bytes) : nullptr;
        if (!p) throw std::bad_alloc();
        return p;
    }
    void do_deallocate(void* p, std::size_t, std::size_t) override { heap_->deallocate(p); }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override { return this == &other; }

    Heap* heap_;
};
