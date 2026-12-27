// The smallest useful coroutine type, for the quiz. Nothing to change. You will write your own later.
#pragma once

#include <coroutine>
#include <exception>
#include <string>

class Walk {
public:
    struct promise_type {
        Walk get_return_object() { return Walk(std::coroutine_handle<promise_type>::from_promise(*this)); }
        std::suspend_always initial_suspend() { return {}; }        // stop before the first line of the body
        std::suspend_always final_suspend() noexcept { return {}; }  // stop after the last line
        void return_void() {}
        void unhandled_exception() { std::terminate(); }
    };

    Walk(const Walk&) = delete;
    Walk& operator=(const Walk&) = delete;
    ~Walk() { handle_.destroy(); }

    void resume() { handle_.resume(); }       // go on until the next stop
    bool done() const { return handle_.done(); }

private:
    explicit Walk(std::coroutine_handle<promise_type> h) : handle_(h) {}
    std::coroutine_handle<promise_type> handle_;
};

// Writes x into the log when it is destroyed.
struct Goodbye {
    std::string& log;
    ~Goodbye() { log += 'x'; }
};

// Something to co_await, which logs what the compiler asks it.
struct Noisy {
    std::string& log;
    bool ready;

    bool await_ready() {
        log += 'r';
        return ready;
    }
    void await_suspend(std::coroutine_handle<>) { log += 's'; }
    void await_resume() { log += 'e'; }
};
