// symmetric_transfer: Bug hunt: the tower of resumes
//
// This Task works. Its tests were green for months. Then somebody awaited it in a loop with a million rounds, and the
// program died with a stack overflow, although nothing in it is recursive. Or is it?
//
// resume() is a normal function call: it returns when the coroutine stops the next time. If a coroutine calls resume()
// on another one, and that one calls resume() on the first again, nobody ever returns, and the stack grows:
//
//     loop --resume()--> leaf --resume()--> loop --resume()--> leaf --resume()--> ...
//
// The way out is called symmetric transfer. await_suspend may return a coroutine_handle instead of void. Then the
// compiler first removes the current coroutine from the stack, and jumps into the returned one:
//
//     std::coroutine_handle<> await_suspend(std::coroutine_handle<> h) { ...; return somebody_else; }
//
// If there is nobody to go to, return std::noop_coroutine(): a coroutine that does nothing, so control goes back to
// whoever called resume() at the bottom.
//
// This exercise is compiled with optimisation, as in production. Some compilers jump only then, and still
// use a call in debug builds.
//
// YOUR TASK: find the two places where one coroutine resumes the other, and use symmetric transfer.
//
// Check it:  ./cppling check symmetric_transfer
// Stuck?     ./cppling hint symmetric_transfer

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
        void await_suspend(Handle self) noexcept {
            if (auto next = self.promise().continuation) next.resume();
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
    void await_suspend(std::coroutine_handle<> waiting) {
        handle_.promise().continuation = waiting;
        handle_.resume();
    }
    void await_resume() {}

private:
    explicit Task(Handle h) : handle_(h) {}
    Handle handle_;
};
