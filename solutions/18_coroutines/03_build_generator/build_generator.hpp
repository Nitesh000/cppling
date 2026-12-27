// build_generator: solution

#pragma once

#include <coroutine>
#include <exception>
#include <optional>
#include <utility>

template <class T>
class Generator {
public:
    struct promise_type;
    using Handle = std::coroutine_handle<promise_type>;

    struct promise_type {
        std::optional<T> value;
        std::exception_ptr error;

        // from_promise finds the frame around the promise: the promise sits at a fixed place inside of it.
        Generator get_return_object() { return Generator(Handle::from_promise(*this)); }
        std::suspend_always initial_suspend() { return {}; }  // lazy: nothing runs before the first next()
        std::suspend_always final_suspend() noexcept { return {}; }  // keep the frame, so that done() works
        std::suspend_always yield_value(T v) {
            value = std::move(v);
            return {};
        }
        void return_void() {}
        // We are inside a catch block here. The exception must not simply fly on: the caller of resume() would get it,
        // which works, but storing it keeps all the rules in one place, next().
        void unhandled_exception() { error = std::current_exception(); }
    };

    // The usual rules for a class that owns something: exactly one owner, and an empty handle after a move.
    Generator(Generator&& other) noexcept : handle_(std::exchange(other.handle_, {})) {}
    Generator& operator=(Generator&& other) noexcept {
        // Swap: `other` now holds our old frame and destroys it when it dies. Safe for g = std::move(g) as well.
        std::swap(handle_, other.handle_);
        return *this;
    }
    ~Generator() {
        if (handle_) handle_.destroy();
    }

    std::optional<T> next() {
        // Resuming a finished coroutine is undefined behaviour, so always ask first.
        if (!handle_ || handle_.done()) return std::nullopt;
        auto& promise = handle_.promise();
        promise.value.reset();  // if the body ends without another co_yield, there must be no old value left
        handle_.resume();
        if (promise.error) std::rethrow_exception(std::exchange(promise.error, {}));
        return std::move(promise.value);
    }

private:
    explicit Generator(Handle h) : handle_(h) {}
    Handle handle_;
};

// std::generator adds iterators (a generator is a range), yields references instead of moving values, accepts an
// allocator for the frame, and handles recursion efficiently. The core is what you see here.
