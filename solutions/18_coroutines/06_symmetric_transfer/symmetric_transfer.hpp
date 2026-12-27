// symmetric_transfer: solution

#pragma once

#include <coroutine>
#include <exception>
#include <utility>

class Task {
public:
    struct promise_type;
    using Handle = std::coroutine_handle<promise_type>;

    struct FinalAwaiter {
        bool await_ready() noexcept { return false; }
        // The finished task leaves the stack before `next` runs, so the depth stays the same however long the loop is.
        std::coroutine_handle<> await_suspend(Handle self) noexcept {
            if (auto next = self.promise().continuation) return next;
            // Never return an empty handle: resuming it is undefined behaviour.
            return std::noop_coroutine();
        }
        void await_resume() noexcept {}
    };

    struct promise_type {
        std::coroutine_handle<> continuation;

        Task get_return_object() { return Task(Handle::from_promise(*this)); }
        std::suspend_always initial_suspend() { return {}; }
        FinalAwaiter final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { std::terminate(); }
    };

    Task(Task&& other) noexcept : handle_(std::exchange(other.handle_, {})) {}
    Task& operator=(Task&&) = delete;
    ~Task() {
        if (handle_) handle_.destroy();
    }

    void start() { handle_.resume(); }
    bool done() const { return handle_.done(); }

    bool await_ready() { return false; }
    // The other direction. Changing only one of the two would still leave one more call on the stack per round.
    std::coroutine_handle<> await_suspend(std::coroutine_handle<> waiting) {
        handle_.promise().continuation = waiting;
        return handle_;
    }
    void await_resume() {}

private:
    explicit Task(Handle h) : handle_(h) {}
    Handle handle_;
};

// There is a third version of await_suspend, which returns bool: false means "don't stop after all, go on at once". It
// helps if the result arrived while you were getting ready to wait. Before C++20 was finished, libraries avoided the tower
// with a "trampoline": every resume went through a queue in an event loop. That still works, and costs a little more.
