// budget_allocator: Containers with your own allocator
//
// Every standard container has one more template parameter, the ALLOCATOR. It is asked whenever the container needs
// memory: std::vector<int> is really std::vector<int, std::allocator<int>>. Companies write their own allocators to
// measure memory, to limit it, or to take it from an arena or from shared memory.
//
// Very little is required. std::allocator_traits fills in everything else:
//
//     template <class T>
//     struct MyAllocator {
//         using value_type = T;
//         T* allocate(std::size_t n);                 // room for n objects, not n bytes
//         void deallocate(T* p, std::size_t n);       // the same n again
//         template <class U> MyAllocator(const MyAllocator<U>&);   // see below
//     };                                              // and operator==
//
// The converting constructor is needed because a std::list<int> never allocates an int. It allocates nodes with an int
// inside, so it converts your allocator for int into one for its nodes. This is called rebinding.
//
// Two allocators are equal if memory from one can be given back to the other. Containers rely on this: when you move
// one vector into another, it may take over the memory only if the allocators are equal.
//
// YOUR TASK: complete BudgetAllocator. All copies of an allocator, also the converted ones, share one Budget.
//   - allocate(n) adds the bytes to budget->used. If that would exceed budget->limit, it throws std::bad_alloc and
//     changes nothing. If n is so large that the number of bytes doesn't fit in std::size_t, it throws
//     std::bad_array_new_length. Get the memory from std::allocator<T>.
//   - deallocate(p, n) gives the memory back and corrects budget->used.
//   - operator== follows the rule above, also for different types T and U.
//
// Check it:  ./cppling check budget_allocator
// Stuck?     ./cppling hint budget_allocator

#pragma once

#include <cstddef>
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

    template <class U>
    BudgetAllocator(const BudgetAllocator<U>& other) : budget_(other.budget()) {}

    T* allocate(std::size_t n) {
        return std::allocator<T>{}.allocate(n);  // TODO: respect the budget
    }

    void deallocate(T* p, std::size_t n) {
        std::allocator<T>{}.deallocate(p, n);  // TODO: correct the budget
    }

    Budget* budget() const { return budget_; }

private:
    Budget* budget_;
};

template <class T, class U>
bool operator==(const BudgetAllocator<T>& a, const BudgetAllocator<U>& b) {
    return true;  // TODO
}
