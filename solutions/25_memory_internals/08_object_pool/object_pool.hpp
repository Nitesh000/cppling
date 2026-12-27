// object_pool: solution

#pragma once

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

template <class T, std::size_t PerChunk = 64>
class ObjectPool {
public:
    struct Returner {
        ObjectPool* pool = nullptr;
        void operator()(T* object) const { pool->destroy(object); }
    };
    // Twice the size of a raw pointer, because the deleter must know the pool. If there is one pool per type, make it a
    // static member instead, and the deleter becomes empty.
    using Pointer = std::unique_ptr<T, Returner>;

    ObjectPool() = default;
    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    template <class... Args>
    T* create(Args&&... args) {
        if (!free_) add_chunk();
        Place* place = free_;
        // The object will overwrite `next`, so read it first.
        Place* rest = place->next;
        try {
            std::construct_at(std::addressof(place->object), std::forward<Args>(args)...);
        } catch (...) {
            // The constructor may have written into the place already. free_ still points here, so repair the link.
            std::construct_at(std::addressof(place->next), rest);
            throw;
        }
        free_ = rest;
        ++in_use_;
        return std::addressof(place->object);
    }

    void destroy(T* object) {
        if (!object) return;
        std::destroy_at(object);
        // All members of a union start at its own address, so the address of the object is the address of the place.
        auto* place = reinterpret_cast<Place*>(object);
        std::construct_at(std::addressof(place->next), free_);
        free_ = place;
        --in_use_;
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

    void add_chunk() {
        // Several separate chunks instead of one growing vector<Place>: growing would move the objects.
        chunks_.push_back(std::make_unique<Place[]>(PerChunk));
        Place* places = chunks_.back().get();
        // Link from the back, so that places are handed out from front to back: neighbours in time are neighbours in
        // memory, and the CPU likes that.
        for (std::size_t i = PerChunk; i-- > 0;) {
            places[i].next = free_;
            free_ = &places[i];
        }
    }

    // One warning for practice: tools like AddressSanitizer can't see a use-after-free inside a pool, because for them
    // the memory is still allocated. Serious pools tell ASan about it with __asan_poison_memory_region.
    std::vector<std::unique_ptr<Place[]>> chunks_;
    Place* free_ = nullptr;
    std::size_t in_use_ = 0;
};
