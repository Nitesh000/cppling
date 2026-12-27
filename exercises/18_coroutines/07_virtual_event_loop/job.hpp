// A coroutine that starts at once and cleans up after itself when it ends. Nobody waits for it. Nothing to change here.
#pragma once

#include <coroutine>
#include <exception>

struct Job {
    struct promise_type {
        Job get_return_object() { return {}; }
        std::suspend_never initial_suspend() { return {}; }
        std::suspend_never final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { std::terminate(); }
    };
};
