// Task and EventLoop: the pieces from the previous exercises, ready to use. Nothing to change here.
#pragma once

#include <chrono>
#include <coroutine>
#include <exception>
#include <map>
#include <optional>
#include <set>
#include <type_traits>
#include <utility>

namespace detail {

struct PromiseBase {
    std::exception_ptr error;
    std::coroutine_handle<> continuation;

    struct FinalAwaiter {
        bool await_ready() noexcept { return false; }
        template <class P>
        std::coroutine_handle<> await_suspend(std::coroutine_handle<P> self) noexcept {
            if (auto next = self.promise().continuation) return next;
            return std::noop_coroutine();
        }
        void await_resume() noexcept {}
    };

    std::suspend_always initial_suspend() { return {}; }
    FinalAwaiter final_suspend() noexcept { return {}; }
    void unhandled_exception() { error = std::current_exception(); }
};

template <class T>
struct Promise : PromiseBase {
    std::optional<T> value;
    void return_value(T v) { value = std::move(v); }
    T take() { return std::move(*value); }
};
template <>
struct Promise<void> : PromiseBase {
    void return_void() {}
    void take() {}
};

}  // namespace detail

// A lazy coroutine with one result. `co_await std::move(task)` or `co_await some_function()` runs it.
template <class T = void>
class [[nodiscard]] Task {
public:
    struct promise_type : detail::Promise<T> {
        Task get_return_object() { return Task(std::coroutine_handle<promise_type>::from_promise(*this)); }
    };

    Task(Task&& other) noexcept : handle_(std::exchange(other.handle_, {})) {}
    Task& operator=(Task&& other) noexcept {
        std::swap(handle_, other.handle_);
        return *this;
    }
    ~Task() {
        if (handle_) handle_.destroy();
    }

    bool await_ready() { return false; }
    std::coroutine_handle<> await_suspend(std::coroutine_handle<> waiting) {
        handle_.promise().continuation = waiting;
        return handle_;
    }
    T await_resume() {
        if (handle_.promise().error) std::rethrow_exception(handle_.promise().error);
        return handle_.promise().take();
    }

private:
    explicit Task(std::coroutine_handle<promise_type> h) : handle_(h) {}
    std::coroutine_handle<promise_type> handle_;
};

// An event loop with a simulated clock.
class EventLoop {
public:
    using Time = std::chrono::milliseconds;

    EventLoop() = default;
    EventLoop(const EventLoop&) = delete;
    EventLoop& operator=(const EventLoop&) = delete;
    ~EventLoop() {
        while (!roots_.empty()) {
            auto h = std::coroutine_handle<>::from_address(*roots_.begin());
            roots_.erase(roots_.begin());
            h.destroy();
        }
    }

    Time now() const { return now_; }

    // co_await loop.sleep(10ms)
    auto sleep(Time duration) {
        struct Awaiter {
            EventLoop& loop;
            Time due;
            bool await_ready() const { return false; }
            void await_suspend(std::coroutine_handle<> h) { loop.timers_.emplace(due, h); }
            void await_resume() const {}
        };
        return Awaiter{*this, now_ + duration};
    }

    // Resumes h soon, from the loop, at the current time.
    void post(std::coroutine_handle<> h) { timers_.emplace(now_, h); }

    // Runs a task on its own, next to all others. It starts when the loop gets to it. An exception that leaves the task
    // comes out of run().
    void spawn(Task<void> task) { post(run_root(std::move(task)).handle); }

    // Goes on until nothing is left to resume.
    void run() {
        while (!timers_.empty()) {
            auto [time, h] = *timers_.begin();
            timers_.erase(timers_.begin());
            now_ = time;
            h.resume();
            if (error_) std::rethrow_exception(std::exchange(error_, {}));
        }
    }

    // How many spawned tasks haven't finished. If this isn't 0 after run(), they wait for something that never comes.
    int unfinished() const { return static_cast<int>(roots_.size()); }

private:
    struct Root {
        struct promise_type {
            Root get_return_object() { return {std::coroutine_handle<promise_type>::from_promise(*this)}; }
            std::suspend_always initial_suspend() { return {}; }
            std::suspend_never final_suspend() noexcept { return {}; }
            void return_void() {}
            void unhandled_exception() { std::terminate(); }
        };
        std::coroutine_handle<> handle;
    };
    struct GetHandle {
        std::coroutine_handle<> handle{};
        bool await_ready() { return false; }
        bool await_suspend(std::coroutine_handle<> h) {
            handle = h;
            return false;
        }
        std::coroutine_handle<> await_resume() { return handle; }
    };
    Root run_root(Task<void> task) {
        Root root = make_root(std::move(task));
        roots_.insert(root.handle.address());
        return root;
    }
    Root make_root(Task<void> task) {
        auto self = co_await GetHandle{};
        try {
            co_await task;
        } catch (...) {
            error_ = std::current_exception();
        }
        roots_.erase(self.address());
    }

    Time now_{0};
    std::multimap<Time, std::coroutine_handle<>> timers_;
    std::set<void*> roots_;
    std::exception_ptr error_;
};

// Runs a task on the loop until it is finished, and returns its result. For main() and for tests.
template <class T>
Task<void> store_result(Task<T> task, std::optional<T>& out) {
    out = co_await task;
}
template <class T>
std::optional<T> run_task(EventLoop& loop, Task<T> task) {
    std::optional<T> out;
    loop.spawn(store_result(std::move(task), out));
    loop.run();
    return out;
}
