// lazy_task: solution

#pragma once

#include <coroutine>
#include <exception>
#include <optional>
#include <utility>

template <class T>
class Task {
public:
    struct promise_type;
    using Handle = std::coroutine_handle<promise_type>;

    // At the end, go on with whoever waits for us.
    struct FinalAwaiter {
        bool await_ready() noexcept { return false; }
        // Returning a handle means "resume this one next", without growing the stack. The next exercise is about it.
        // `return void and call continuation.resume()` works too, for short chains.
        std::coroutine_handle<> await_suspend(Handle self) noexcept {
            if (auto next = self.promise().continuation) return next;
            return std::noop_coroutine();  // nobody waits: back to the caller of resume()
        }
        void await_resume() noexcept {}
    };

    struct promise_type {
        std::optional<T> value;
        std::exception_ptr error;
        std::coroutine_handle<> continuation;

        Task get_return_object() { return Task(Handle::from_promise(*this)); }
        std::suspend_always initial_suspend() { return {}; }
        FinalAwaiter final_suspend() noexcept { return {}; }
        void return_value(T v) { value = std::move(v); }
        void unhandled_exception() { error = std::current_exception(); }
    };

    Task(Task&& other) noexcept : handle_(std::exchange(other.handle_, {})) {}
    Task& operator=(Task&& other) noexcept {
        std::swap(handle_, other.handle_);
        return *this;
    }
    ~Task() {
        // The task is a temporary object in the waiting coroutine: `co_await price(s)` destroys it at the semicolon,
        // when it stands at its final suspension point. That is why final_suspend must really suspend.
        if (handle_) handle_.destroy();
    }

    void start() { handle_.resume(); }
    bool done() const { return handle_.done(); }

    T result() {
        auto& p = handle_.promise();
        if (p.error) std::rethrow_exception(p.error);
        return std::move(*p.value);
    }

    // The awaiter for `co_await task`.
    bool await_ready() { return false; }
    std::coroutine_handle<> await_suspend(std::coroutine_handle<> waiting) {
        handle_.promise().continuation = waiting;
        return handle_;  // start the task
    }
    T await_resume() { return result(); }

private:
    explicit Task(Handle h) : handle_(h) {}
    Handle handle_;
};

// Task<void> needs a second promise type with return_void instead of return_value: a promise may only have one of them.
// Libraries such as cppcoro, folly::coro or asio::awaitable are built around the same idea. C++26 brings std::execution::task.
