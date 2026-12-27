// own_shared_ptr: Counting owners
//
// Several SharedPtr can own one object. The last one to go deletes it. For that, all of them must know the same counter.
// It lives in a CONTROL BLOCK on the heap, next to the object:
//
//     SharedPtr a [object][control] ---+
//     SharedPtr b [object][control] ---+--> control block: strong 2, weak 1 (+1), how to destroy the object
//     WeakPtr   w [object][control] ---+
//
// A WeakPtr watches without owning. It must be able to ask "is the object still alive?" at any time, so the control
// block has to live longer than the object. That's why there are two counters:
//   - strong reaches 0: destroy the object.
//   - weak reaches 0: delete the control block. All SharedPtr together count as ONE weak owner.
//
// Owners may live in different threads, so the counters are atomic. fetch_sub returns the value BEFORE the subtraction:
// exactly one thread sees the 1, and this one cleans up.
//
// make_shared puts object and control block into one allocation. That is faster, and both are close together in memory.
//
// YOUR TASK: complete SharedPtr, WeakPtr and make_shared_own.
//   - SharedPtr(p) remembers the original type: SharedPtr<Base>(new Derived) calls the destructor of Derived, even if the
//     one of Base isn't virtual.
//   - Copy, move, assignment, reset, conversion from SharedPtr<Derived> to SharedPtr<Base>.
//   - WeakPtr::lock() returns a SharedPtr, or an empty one if the object is gone. It must never bring back an object whose
//     strong count has already reached 0, not even for a moment.
//   - make_shared_own<T>(args...) allocates exactly once.
//
// Check it:  ./cppling check own_shared_ptr
// Stuck?     ./cppling hint own_shared_ptr

#pragma once

#include <atomic>
#include <memory>
#include <type_traits>
#include <utility>

struct ControlBlock {
    std::atomic<long> strong{1};
    std::atomic<long> weak{1};  // 1 for all SharedPtr together

    virtual ~ControlBlock() = default;
    virtual void destroy_object() = 0;

    // TODO: helpers to add and drop owners of both kinds
};

// TODO: two classes derived from ControlBlock. One holds a pointer to the object, the other holds the object itself.

template <class T>
class WeakPtr;

template <class T>
class SharedPtr {
public:
    SharedPtr() = default;

    template <class U>
        requires std::is_convertible_v<U*, T*>
    explicit SharedPtr(U* p) {
        delete p;  // TODO: own it instead
    }

    SharedPtr(const SharedPtr& other) {
        // TODO
    }
    SharedPtr(SharedPtr&& other) noexcept {
        // TODO
    }
    template <class U>
        requires std::is_convertible_v<U*, T*>
    SharedPtr(const SharedPtr<U>& other) {
        // TODO
    }

    SharedPtr& operator=(SharedPtr other) noexcept {
        // TODO
        return *this;
    }
    ~SharedPtr() {
        // TODO
    }

    void reset() { *this = SharedPtr(); }

    T* get() const { return object_; }
    T& operator*() const { return *object_; }
    T* operator->() const { return object_; }
    explicit operator bool() const { return object_ != nullptr; }
    long use_count() const { return control_ ? control_->strong.load() : 0; }

private:
    template <class>
    friend class SharedPtr;
    template <class>
    friend class WeakPtr;
    template <class U, class... Args>
    friend SharedPtr<U> make_shared_own(Args&&... args);

    T* object_ = nullptr;
    ControlBlock* control_ = nullptr;
};

template <class T>
class WeakPtr {
public:
    WeakPtr() = default;
    WeakPtr(const SharedPtr<T>& shared) {
        // TODO
    }
    WeakPtr(const WeakPtr& other) {
        // TODO
    }
    WeakPtr& operator=(WeakPtr other) noexcept {
        // TODO
        return *this;
    }
    ~WeakPtr() {
        // TODO
    }

    bool expired() const { return !control_ || control_->strong.load() == 0; }

    SharedPtr<T> lock() const {
        return {};  // TODO
    }

private:
    T* object_ = nullptr;
    ControlBlock* control_ = nullptr;
};

template <class T, class... Args>
SharedPtr<T> make_shared_own(Args&&... args) {
    return SharedPtr<T>(new T(std::forward<Args>(args)...));  // TODO: one allocation instead of two
}
