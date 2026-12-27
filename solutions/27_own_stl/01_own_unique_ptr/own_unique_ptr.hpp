// own_unique_ptr: solution

#pragma once

#include <memory>
#include <type_traits>
#include <utility>

template <class T, class Deleter = std::default_delete<T>>
class UniquePtr {
public:
    UniquePtr() = default;
    explicit UniquePtr(T* p) : pointer_(p) {}
    UniquePtr(T* p, Deleter d) : pointer_(p), deleter_(std::move(d)) {}

    ~UniquePtr() { reset(); }

    UniquePtr(UniquePtr&& other) noexcept : pointer_(other.release()), deleter_(std::move(other.deleter_)) {}

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        // release() first: for `a = std::move(a)` it takes the pointer out, and reset puts it back in. No `if` needed.
        reset(other.release());
        deleter_ = std::move(other.deleter_);
        return *this;
    }

    // `b = std::move(d)` with a Derived pointer works through this constructor and the assignment above.
    template <class U, class E>
        requires std::is_convertible_v<U*, T*> && std::is_convertible_v<E, Deleter>
    UniquePtr(UniquePtr<U, E>&& other) noexcept : pointer_(other.release()), deleter_(std::move(other.get_deleter())) {}

    // std::exchange stores a new value and returns the old one: the whole of move semantics in one word.
    T* release() noexcept { return std::exchange(pointer_, nullptr); }

    void reset(T* p = nullptr) noexcept {
        T* old = std::exchange(pointer_, p);
        if (old) deleter_(old);
    }

    T* get() const noexcept { return pointer_; }
    T& operator*() const { return *pointer_; }
    T* operator->() const noexcept { return pointer_; }
    explicit operator bool() const noexcept { return pointer_ != nullptr; }
    Deleter& get_deleter() noexcept { return deleter_; }

private:
    T* pointer_ = nullptr;
    // Before C++20, libraries used an empty base class for this. The effect is the same: 8 bytes instead of 16.
    [[no_unique_address]] Deleter deleter_{};
};

template <class T, class... Args>
UniquePtr<T> make_own(Args&&... args) {
    return UniquePtr<T>(new T(std::forward<Args>(args)...));
}
