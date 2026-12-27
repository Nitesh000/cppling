// build_generator: Inside the machine
//
// Now you build the machine yourself. When the compiler meets a coroutine, it looks for a type called `promise_type`
// inside the return type, and calls its functions at fixed moments:
//
//     Generator g = numbers();        promise_type is created, get_return_object() makes the Generator
//                                     co_await initial_suspend()
//     co_yield 7;                     co_await yield_value(7)
//     an exception leaves the body    unhandled_exception()
//     co_return; or the closing }     return_void()
//     at the very end                 co_await final_suspend()
//
// Where a std::suspend_always is returned, the coroutine stops. The promise lives in the coroutine frame, so it is the
// mailbox between the coroutine and its owner. A std::coroutine_handle<promise_type> h is the remote control:
//
//     h.resume();   h.done();   h.promise();   h.destroy();      // destroy frees the frame, exactly once
//
// If the coroutine stops at final_suspend, the frame stays until you destroy it. If it doesn't, the frame is gone when
// the body ends, and the handle points to nothing. h.done() needs the first variant.
//
// YOUR TASK: complete the generator.
//   - Nothing runs before the first next().
//   - next() returns the next value, or nothing at the end, no matter how often you ask then.
//   - An exception in the body comes out of next(). After that, the series has ended.
//   - The generator owns the frame: no leaks, no double destruction, and it can be moved but not copied.
//   - It works for values that can only be moved.
//
// Check it:  ./cppling check build_generator
// Stuck?     ./cppling hint build_generator

#pragma once

#include <coroutine>
#include <exception>
#include <optional>
#include <utility>

template <class T>
class Generator {
public:
    struct promise_type {
        // TODO: this version compiles, but it never stops and forgets everything.
        Generator get_return_object() { return {}; }
        std::suspend_never initial_suspend() { return {}; }
        std::suspend_never final_suspend() noexcept { return {}; }
        std::suspend_never yield_value(T value) { return {}; }
        void return_void() {}
        void unhandled_exception() {}
    };

    std::optional<T> next() {
        // TODO
        return std::nullopt;
    }
};
