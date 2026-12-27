// crooked_arena: Bug hunt: the crooked arena
//
// An ARENA (or bump allocator) is the fastest allocator there is. It owns one big block of memory and a position in it.
// Each request moves the position forward. Nothing is freed on its own; the whole arena is emptied at once:
//
//     [ Request ][ header ][pad][ body  ][ ...free... ]
//                                        ^ used_
//
// This fits work that ends all together: one web request, one frame of a game, one parsed file. Compilers use arenas
// for their syntax trees.
//
// Two details need care. The next object may need a gap in front of it, to be aligned. And emptying the arena must
// still run the destructors, because a std::string in the arena can own memory outside of it. This arena keeps a list
// of them.
//
// YOUR TASK: the arena below has four bugs, all in allocate and reset. Find and fix them. The rules it should follow:
//   - allocate(size, alignment) returns aligned memory inside the block, or throws std::bad_alloc and changes nothing.
//     It wastes no more bytes than the alignment needs.
//   - reset() destroys the objects, the newest first, each exactly once. Then all of the block can be used again.
//
// Check it:  ./cppling check crooked_arena
// Stuck?     ./cppling hint crooked_arena

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

class Arena {
public:
    explicit Arena(std::size_t capacity) : block_(new std::byte[capacity]), capacity_(capacity) {}
    ~Arena() { reset(); }
    Arena(const Arena&) = delete;
    Arena& operator=(const Arena&) = delete;

    void* allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t)) {
        const auto address = reinterpret_cast<std::uintptr_t>(block_.get()) + used_;
        const std::size_t gap = address % alignment;
        if (used_ + size > capacity_) throw std::bad_alloc();
        void* result = block_.get() + used_ + gap;
        used_ += gap + size;
        return result;
    }

    // Creates a T in the arena. It lives until reset().
    template <class T, class... Args>
    T& make(Args&&... args) {
        T* object = std::construct_at(static_cast<T*>(allocate(sizeof(T), alignof(T))), std::forward<Args>(args)...);
        if constexpr (!std::is_trivially_destructible_v<T>)
            destructors_.push_back({object, [](void* p) { std::destroy_at(static_cast<T*>(p)); }});
        return *object;
    }

    void reset() {
        for (auto& d : destructors_) d.destroy(d.object);
        used_ = 0;
    }

    std::size_t used() const { return used_; }
    std::size_t capacity() const { return capacity_; }

private:
    struct Destructor {
        void* object;
        void (*destroy)(void*);
    };

    std::unique_ptr<std::byte[]> block_;
    std::size_t capacity_;
    std::size_t used_ = 0;
    std::vector<Destructor> destructors_;
};
