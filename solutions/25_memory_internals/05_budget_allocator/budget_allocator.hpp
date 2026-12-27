// budget_allocator: solution

#pragma once

#include <cstddef>
#include <limits>
#include <memory>
#include <new>

struct Budget {
    std::size_t limit = 0;
    std::size_t used = 0;
};

template <class T>
class BudgetAllocator {
public:
    using value_type = T;

    explicit BudgetAllocator(Budget& budget) : budget_(&budget) {}

    // Not explicit: containers convert allocators silently when they rebind them.
    template <class U>
    BudgetAllocator(const BudgetAllocator<U>& other) : budget_(other.budget()) {}

    T* allocate(std::size_t n) {
        // Check before multiplying. A wrapped-around size gives a tiny block for a huge request, a classic security hole.
        if (n > std::numeric_limits<std::size_t>::max() / sizeof(T)) throw std::bad_array_new_length();
        const std::size_t bytes = n * sizeof(T);
        if (bytes > budget_->limit - budget_->used) throw std::bad_alloc();
        T* p = std::allocator<T>{}.allocate(n);
        budget_->used += bytes;  // after allocate, which may throw as well
        return p;
    }

    void deallocate(T* p, std::size_t n) {
        std::allocator<T>{}.deallocate(p, n);
        budget_->used -= n * sizeof(T);
    }

    Budget* budget() const { return budget_; }

private:
    // A pointer, not a reference: allocators must be assignable.
    Budget* budget_;
};

// With an operator== that always says true, a moved vector takes memory from one budget and gives it back to another.
// Because the allocators can differ, `target = std::move(source)` may now have to move every element. If you want the
// allocator to travel along instead, add `using propagate_on_container_move_assignment = std::true_type;`.
template <class T, class U>
bool operator==(const BudgetAllocator<T>& a, const BudgetAllocator<U>& b) {
    return a.budget() == b.budget();
}
