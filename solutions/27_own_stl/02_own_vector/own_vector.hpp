// own_vector: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>

template <class T>
class Vector {
public:
    Vector() = default;

    // `Vector()` runs first and completes the object. If a copy throws after that, the destructor cleans up for us.
    // Without this delegation, a constructor that throws gets no destructor call, and the block would leak.
    Vector(const Vector& other) : Vector() {
        reserve(other.size_);
        for (const T& value : other) emplace_back(value);
    }
    Vector(Vector&& other) noexcept { swap(other); }

    // Copy and swap: everything that can fail happens in the copy, then the swap can't fail. Self-assignment is safe.
    // The cost: the existing block is never reused. std::vector does reuse it, and gives only the basic guarantee.
    Vector& operator=(const Vector& other) {
        Vector copy(other);
        swap(copy);
        return *this;
    }
    Vector& operator=(Vector&& other) noexcept {
        Vector taken(std::move(other));
        swap(taken);
        return *this;
    }
    ~Vector() {
        clear();
        free_block(data_, capacity_);
    }

    void reserve(std::size_t capacity) {
        if (capacity > capacity_) grow(capacity, [](T*) { return 0; });
    }

    template <class... Args>
    T& emplace_back(Args&&... args) {
        if (size_ < capacity_)
            std::construct_at(data_ + size_, std::forward<Args>(args)...);
        else
            // The new element is created in the new block BEFORE the old ones move. So args may refer to an element of this
            // vector, and if the constructor throws, nothing has happened yet.
            grow(std::max<std::size_t>(1, capacity_ * 2), [&](T* place) {
                std::construct_at(place, std::forward<Args>(args)...);
                return 1;
            });
        return data_[size_++];
    }
    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value) { emplace_back(std::move(value)); }

    void pop_back() { std::destroy_at(data_ + --size_); }
    void clear() {
        std::destroy_n(data_, size_);
        size_ = 0;
    }

    void swap(Vector& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    T* data() { return data_; }
    const T* data() const { return data_; }
    T& operator[](std::size_t i) { return data_[i]; }
    const T& operator[](std::size_t i) const { return data_[i]; }
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

private:
    static void free_block(T* p, std::size_t capacity) {
        if (p) std::allocator<T>{}.deallocate(p, capacity);
    }

    // Moves house. `create_extra` may build one more element behind the existing ones, and returns how many it built.
    template <class F>
    void grow(std::size_t capacity, F create_extra) {
        T* block = std::allocator<T>{}.allocate(capacity);
        std::size_t done = 0;
        int extra = 0;
        try {
            extra = create_extra(block + size_);
            for (; done < size_; ++done) std::construct_at(block + done, std::move_if_noexcept(data_[done]));
        } catch (...) {
            std::destroy_n(block, done);
            std::destroy_n(block + size_, extra);
            free_block(block, capacity);
            throw;
        }
        std::destroy_n(data_, size_);
        free_block(data_, capacity_);
        data_ = block;
        capacity_ = capacity;
    }

    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};
