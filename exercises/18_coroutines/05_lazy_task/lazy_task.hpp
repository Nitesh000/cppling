// lazy_task: Coroutines that call coroutines
//
// A generator talks to a loop. A Task<T> is a coroutine that computes one result, and other coroutines can co_await it, as
// if it were a function call:
//
//     Task<int> price(Shop& s) { ... co_return 3; }
//     Task<int> bill(Shop& s)  { co_return co_await price(s) + co_await price(s); }
//
// Who resumes whom? Before `bill` stops, it gives its own handle to `price`. This is called the continuation: "when you
// are finished, go on with this one".
//
//     bill:   co_await price() ---- start ---> price runs ... co_return 3
//     bill:   goes on with 3   <--- resume the continuation --- final_suspend
//
// The result, or the exception, waits in the promise until await_resume picks it up.
//
// YOUR TASK: complete Task<T>.
//   - Lazy: nothing runs before the task is awaited or start() is called.
//   - `co_await task` runs the task, returns its result, or throws its exception.
//   - start() begins a task from normal code. done() tells whether it has ended, result() gives the result or throws.
//   - Task owns its frame and can only be moved. Tasks are awaited once.
//   Hint for final_suspend: it returns an awaiter of your own, whose await_suspend resumes the continuation, if any.
//
// Check it:  ./cppling check lazy_task
// Stuck?     ./cppling hint lazy_task

#pragma once

#include <coroutine>
#include <exception>
#include <optional>
#include <utility>

template <class T>
class Task {
public:
    struct promise_type {
        // TODO: compiles, but runs everything at once and forgets the result
        Task get_return_object() { return {}; }
        std::suspend_never initial_suspend() { return {}; }
        std::suspend_never final_suspend() noexcept { return {}; }
        void return_value(T value) {}
        void unhandled_exception() {}
    };

    void start() {
        // TODO
    }

    bool done() const {
        return false;  // TODO
    }

    T result() {
        return T{};  // TODO
    }

    // The awaiter for `co_await task`.
    bool await_ready() { return true; }              // TODO
    void await_suspend(std::coroutine_handle<>) {}   // TODO
    T await_resume() { return T{}; }                 // TODO
};
