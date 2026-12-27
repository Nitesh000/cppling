// object_pool: Recycle, don't reallocate
//
// A game creates and destroys thousands of bullets per second, a server thousands of connections. All have the same
// type, so the same size. An OBJECT POOL gets memory for many of them at once, in chunks, and recycles the places.
//
// The trick is the FREE LIST: a free place holds no object, so its bytes can store a pointer to the next free place.
// The list needs no extra memory at all:
//
//     free_ ---> [ next ]---> [ next ]---> nullptr
//     chunk:  [Bullet][ next ][Bullet][Bullet][ next ]
//
// Creating means taking the first place off the list, destroying means putting it back in front. Both take a few
// instructions. The most recently freed place is used first, because it is probably still in the CPU's cache.
//
// A `union` describes such a place. It holds one of its members at a time, and constructs none of them by itself.
//
// YOUR TASK: complete ObjectPool.
//   - create(args...) constructs a T in a free place. If there is none, it adds a chunk with PerChunk places. Objects
//     never move, so pointers to them stay valid. If the constructor throws, the place becomes free again.
//   - destroy(object) destroys it and frees its place. nullptr is allowed and does nothing.
//   - make(args...) returns a std::unique_ptr that calls destroy on its own.
//   - in_use() is the number of living objects, capacity() the number of places.
//   - Whoever destroys the pool promises that no objects are left. You don't need to check that.
//
// Check it:  ./cppling check object_pool
// Stuck?     ./cppling hint object_pool

#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

template <class T, std::size_t PerChunk = 64>
class ObjectPool {
public:
    struct Returner {
        ObjectPool* pool = nullptr;
        void operator()(T* object) const {
            // TODO
        }
    };
    using Pointer = std::unique_ptr<T, Returner>;

    ObjectPool() = default;
    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    template <class... Args>
    T* create(Args&&... args) {
        throw std::logic_error("create isn't written yet");  // TODO
    }

    void destroy(T* object) {
        // TODO
    }

    template <class... Args>
    Pointer make(Args&&... args) {
        return Pointer(create(std::forward<Args>(args)...), Returner{this});
    }

    std::size_t in_use() const { return in_use_; }
    std::size_t capacity() const { return chunks_.size() * PerChunk; }

private:
    union Place {
        Place* next;
        T object;

        Place() : next(nullptr) {}
        ~Place() {}  // the pool knows whether there is an object, the union doesn't
    };

    std::vector<std::unique_ptr<Place[]>> chunks_;
    Place* free_ = nullptr;
    std::size_t in_use_ = 0;
};
