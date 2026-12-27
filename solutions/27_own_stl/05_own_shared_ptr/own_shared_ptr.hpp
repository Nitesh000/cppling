// own_shared_ptr: solution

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

    // Adding an owner needs no ordering: the caller already has one, so the object can't disappear meanwhile.
    void add_strong() { strong.fetch_add(1, std::memory_order_relaxed); }
    void add_weak() { weak.fetch_add(1, std::memory_order_relaxed); }

    // Dropping needs acquire and release: whoever destroys the object must see everything the other owners did to it.
    void drop_strong() {
        if (strong.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            destroy_object();
            drop_weak();  // the one weak reference that all SharedPtr hold together
        }
    }
    void drop_weak() {
        if (weak.fetch_sub(1, std::memory_order_acq_rel) == 1) delete this;
    }

    // "Add one, unless it is zero" must be a single step. With `if (strong > 0) ++strong;` the last owner could leave
    // between the test and the addition, and we would hand out a destroyed object.
    bool try_add_strong() {
        long n = strong.load(std::memory_order_relaxed);
        while (n > 0)
            if (strong.compare_exchange_weak(n, n + 1, std::memory_order_acq_rel, std::memory_order_relaxed)) return true;
        return false;
    }
};

// U is the type at the time of `new`. This is type erasure: the SharedPtr<Base> knows only ControlBlock, but the virtual
// function knows Derived.
template <class U>
struct PointerBlock final : ControlBlock {
    explicit PointerBlock(U* p) : object(p) {}
    void destroy_object() override { delete object; }
    U* object;
};

template <class T>
struct ObjectBlock final : ControlBlock {
    template <class... Args>
    explicit ObjectBlock(Args&&... args) {
        std::construct_at(&object, std::forward<Args>(args)...);
    }
    ~ObjectBlock() override {}  // the object was destroyed long ago, by destroy_object
    void destroy_object() override { std::destroy_at(&object); }

    // In a union, because the object dies before the block does.
    union {
        T object;
    };
};

template <class T>
class WeakPtr;

template <class T>
class SharedPtr {
public:
    SharedPtr() = default;

    template <class U>
        requires std::is_convertible_v<U*, T*>
    explicit SharedPtr(U* p) {
        std::unique_ptr<U> guard(p);  // if there is no memory for the control block, the object must not leak
        control_ = new PointerBlock<U>(p);
        object_ = guard.release();
    }

    SharedPtr(const SharedPtr& other) : object_(other.object_), control_(other.control_) {
        if (control_) control_->add_strong();
    }
    SharedPtr(SharedPtr&& other) noexcept
        : object_(std::exchange(other.object_, nullptr)), control_(std::exchange(other.control_, nullptr)) {}  // no atomic operation
    // object_ is stored separately because a Derived* and its Base* can be different addresses.
    template <class U>
        requires std::is_convertible_v<U*, T*>
    SharedPtr(const SharedPtr<U>& other) : object_(other.object_), control_(other.control_) {
        if (control_) control_->add_strong();
    }

    SharedPtr& operator=(SharedPtr other) noexcept {  // `other` lets our old object go when it is destroyed
        std::swap(object_, other.object_);
        std::swap(control_, other.control_);
        return *this;
    }
    ~SharedPtr() {
        if (control_) control_->drop_strong();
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

    // Takes over a strong count that already exists.
    SharedPtr(T* object, ControlBlock* control) : object_(object), control_(control) {}

    T* object_ = nullptr;
    ControlBlock* control_ = nullptr;
};

template <class T>
class WeakPtr {
public:
    WeakPtr() = default;
    WeakPtr(const SharedPtr<T>& shared) : object_(shared.object_), control_(shared.control_) {
        if (control_) control_->add_weak();
    }
    WeakPtr(const WeakPtr& other) : object_(other.object_), control_(other.control_) {
        if (control_) control_->add_weak();
    }
    WeakPtr& operator=(WeakPtr other) noexcept {
        std::swap(object_, other.object_);
        std::swap(control_, other.control_);
        return *this;
    }
    ~WeakPtr() {
        if (control_) control_->drop_weak();
    }

    bool expired() const { return !control_ || control_->strong.load() == 0; }

    SharedPtr<T> lock() const {
        if (!control_ || !control_->try_add_strong()) return {};
        return SharedPtr<T>(object_, control_);
    }

private:
    T* object_ = nullptr;
    ControlBlock* control_ = nullptr;
};

// One allocation instead of two. The drawback: as long as a WeakPtr exists, the memory of the object can't be freed,
// because it is part of the block. For huge objects with long-lived weak pointers, SharedPtr(new T) is better.
template <class T, class... Args>
SharedPtr<T> make_shared_own(Args&&... args) {
    auto* block = new ObjectBlock<T>(std::forward<Args>(args)...);
    return SharedPtr<T>(&block->object, block);
}
