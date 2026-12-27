// own_optional: solution

#pragma once

#include <memory>
#include <stdexcept>
#include <utility>

template <class T>
class Optional {
public:
    Optional() {}
    Optional(T value) : full_(true) { std::construct_at(&value_, std::move(value)); }

    // Bug 1: an empty optional has no value to copy.
    Optional(const Optional& other) : full_(other.full_) {
        if (full_) std::construct_at(&value_, other.value_);
    }

    Optional(Optional&& other) noexcept : full_(other.full_) {
        if (full_) std::construct_at(&value_, std::move(other.value_));
    }

    // Bug 2: resetting first destroys the source if both are the same object. The four cases from the table solve that
    // on the way: an object that is assigned to itself takes care of it in its own operator=.
    Optional& operator=(const Optional& other) {
        if (full_ && other.full_)
            value_ = other.value_;
        else if (other.full_)
            emplace(other.value_);
        else
            reset();
        return *this;
    }

    // Bug 3: moving from an empty optional left the old value in the target.
    Optional& operator=(Optional&& other) noexcept {
        if (full_ && other.full_)
            value_ = std::move(other.value_);
        else if (other.full_)
            emplace(std::move(other.value_));
        else
            reset();
        return *this;
    }

    ~Optional() { reset(); }

    // Bugs 4 and 5: the old value was never destroyed, and the flag was set too early. If the constructor throws, the
    // flag must still be false, or the destructor will destroy an object that never existed.
    template <class... Args>
    T& emplace(Args&&... args) {
        reset();
        std::construct_at(&value_, std::forward<Args>(args)...);
        full_ = true;
        return value_;
    }

    void reset() noexcept {
        if (full_) std::destroy_at(&value_);
        full_ = false;
    }

    bool has_value() const noexcept { return full_; }
    explicit operator bool() const noexcept { return full_; }

    T& value() {
        if (!full_) throw std::logic_error("the optional is empty");
        return value_;
    }
    T& operator*() { return value_; }
    T* operator->() { return &value_; }

    T value_or(T fallback) const { return full_ ? value_ : std::move(fallback); }

private:
    // std::optional goes further: if T is trivially copyable, so is the optional, which lets it travel in registers. With
    // C++20 you can write several copy constructors, and choose with `requires std::is_trivially_copy_constructible_v<T>`.
    union {
        T value_;
    };
    bool full_ = false;
};
