// crooked_arena: solution

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <ranges>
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
        // Bug 1: address % alignment says how far we are BEHIND the last aligned address. We need the way to the next
        // one, and 0 if we are already there, hence the second %.
        const std::size_t gap = (alignment - address % alignment) % alignment;

        // Bugs 2 and 3: the check forgot the gap, and `used_ + size` can wrap around to a small number. Compare against
        // what is left instead: a subtraction whose result you know to be positive can't wrap. The standard library
        // offers all of this as std::align.
        const std::size_t left = capacity_ - used_;
        if (gap > left || size > left - gap) throw std::bad_alloc();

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
        // Bug 4: newest first, like everywhere in C++, and forget the list afterwards. Otherwise the next reset
        // destroys the same objects again.
        for (auto& d : destructors_ | std::views::reverse) d.destroy(d.object);
        destructors_.clear();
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
    // Real arenas often keep this list inside the arena itself, or accept only trivially destructible types.
    std::vector<Destructor> destructors_;
};
