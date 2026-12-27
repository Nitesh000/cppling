// A small generator, similar to std::generator from C++23. Nothing to change here.
#pragma once

#include <coroutine>
#include <exception>
#include <iterator>
#include <optional>
#include <utility>

template <class T>
class Generator {
public:
    struct promise_type {
        std::optional<T> value;
        std::exception_ptr error;

        Generator get_return_object() { return Generator(std::coroutine_handle<promise_type>::from_promise(*this)); }
        std::suspend_always initial_suspend() { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        std::suspend_always yield_value(T v) {
            value = std::move(v);
            return {};
        }
        void return_void() {}
        void unhandled_exception() { error = std::current_exception(); }
    };

    // Just enough of an iterator for `for (auto& x : generator)`.
    class Iterator {
    public:
        explicit Iterator(std::coroutine_handle<promise_type> h) : handle_(h) {}
        T& operator*() const { return *handle_.promise().value; }
        Iterator& operator++() {
            advance(handle_);
            return *this;
        }
        bool operator==(std::default_sentinel_t) const { return handle_.done(); }

    private:
        std::coroutine_handle<promise_type> handle_;
    };

    Generator(Generator&& other) noexcept : handle_(std::exchange(other.handle_, {})) {}
    Generator& operator=(Generator&& other) noexcept {
        std::swap(handle_, other.handle_);
        return *this;
    }
    ~Generator() {
        if (handle_) handle_.destroy();
    }

    // Runs to the first co_yield. ++ runs to the next one.
    Iterator begin() {
        advance(handle_);
        return Iterator(handle_);
    }
    std::default_sentinel_t end() const { return {}; }

private:
    explicit Generator(std::coroutine_handle<promise_type> h) : handle_(h) {}

    static void advance(std::coroutine_handle<promise_type> h) {
        h.resume();
        if (h.promise().error) std::rethrow_exception(std::exchange(h.promise().error, {}));
    }

    std::coroutine_handle<promise_type> handle_;
};
