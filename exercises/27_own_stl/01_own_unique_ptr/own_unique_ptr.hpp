// own_unique_ptr: std::unique_ptr from scratch
//
// In this chapter you build the most important parts of the standard library yourself. You won't use them at work, but
// afterwards you know what the real ones do, what they cost, and why they have the rules they have.
//
// std::unique_ptr is a class with a pointer in it, and a destructor that deletes. All the rest is about one question: who
// owns the object right now? Moving hands the object over and leaves the source empty:
//
//     before:  a --> [object]     b --> nothing         b = std::move(a);
//     after:   a --> nothing      b --> [object]
//
// How to delete is the job of a second type, the deleter. The default is `delete p`. Others close a file or give memory
// back to a pool. Most deleters have no members, and then the smart pointer should be as small as a plain pointer.
//
// YOUR TASK: complete UniquePtr.
//   - The destructor calls the deleter if there is an object, never for nullptr.
//   - Move constructor and move assignment, also from a UniquePtr<U> whose pointer converts to T* (Derived to Base).
//     The deleter moves along. Moving a pointer to itself changes nothing.
//   - release() gives the object up without deleting it. reset(p) deletes the old object and takes the new one. The new
//     pointer must be in place BEFORE the old object is deleted, because its destructor may look at this UniquePtr.
//   - With a deleter that has no members, sizeof(UniquePtr) is the size of a pointer.
//
// Check it:  ./cppling check own_unique_ptr
// Stuck?     ./cppling hint own_unique_ptr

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

    ~UniquePtr() {
        // TODO
    }

    // Because these exist, the compiler doesn't generate any copy functions.
    UniquePtr(UniquePtr&& other) noexcept {
        // TODO
    }

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        // TODO
        return *this;
    }

    template <class U, class E>
        requires std::is_convertible_v<U*, T*> && std::is_convertible_v<E, Deleter>
    UniquePtr(UniquePtr<U, E>&& other) noexcept {
        // TODO
    }

    T* release() noexcept {
        return nullptr;  // TODO
    }

    void reset(T* p = nullptr) noexcept {
        // TODO
    }

    T* get() const noexcept { return pointer_; }
    T& operator*() const { return *pointer_; }
    T* operator->() const noexcept { return pointer_; }
    explicit operator bool() const noexcept { return pointer_ != nullptr; }
    Deleter& get_deleter() noexcept { return deleter_; }

private:
    T* pointer_ = nullptr;
    Deleter deleter_{};
};

template <class T, class... Args>
UniquePtr<T> make_own(Args&&... args) {
    return UniquePtr<T>(new T(std::forward<Args>(args)...));
}
