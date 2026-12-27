// own_optional: Bug hunt: the haunted optional
//
// An Optional<T> has room for a T and a flag that says whether there is one:
//
//     empty:  [ raw memory ][ false ]          full:  [ T ][ true ]
//
// No heap is involved. The room is a union member, so the compiler neither constructs nor destroys it. All that is
// your job now, and so each function must ask itself: is there an object at this moment?
//
//     target empty, source empty:   nothing to do
//     target empty, source full:    CONSTRUCT a new object in raw memory
//     target full,  source full:    ASSIGN to the object that is there
//     target full,  source empty:   DESTROY it
//
// Assigning to raw memory is a serious error: operator= of a std::string would try to free the memory of a string that
// never existed. Constructing over a living object is wrong too: its destructor never runs, and its memory is lost.
//
// YOUR TASK: this Optional has several bugs. Find and fix them all. The public functions should behave like those of
// std::optional:
//   - emplace destroys the old value first. If the new one can't be constructed, the optional is empty.
//   - A moved-from optional is still full. Its value is a moved-from T.
//   - Assignment of an optional to itself changes nothing.
//
// Check it:  ./cppling check own_optional
// Stuck?     ./cppling hint own_optional

#pragma once

#include <memory>
#include <stdexcept>
#include <utility>

template <class T>
class Optional {
public:
    Optional() {}
    Optional(T value) : full_(true) { std::construct_at(&value_, std::move(value)); }

    Optional(const Optional& other) : full_(other.full_) { std::construct_at(&value_, other.value_); }

    Optional(Optional&& other) noexcept : full_(other.full_) {
        if (full_) std::construct_at(&value_, std::move(other.value_));
    }

    Optional& operator=(const Optional& other) {
        reset();
        if (other.full_) emplace(other.value_);
        return *this;
    }

    Optional& operator=(Optional&& other) noexcept {
        if (other.full_) {
            if (full_)
                value_ = std::move(other.value_);
            else
                emplace(std::move(other.value_));
        }
        return *this;
    }

    ~Optional() { reset(); }

    template <class... Args>
    T& emplace(Args&&... args) {
        full_ = true;
        std::construct_at(&value_, std::forward<Args>(args)...);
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
    union {
        T value_;
    };
    bool full_ = false;
};
