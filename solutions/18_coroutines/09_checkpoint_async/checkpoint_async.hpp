// checkpoint_async: solution

#pragma once

#include <algorithm>
#include <coroutine>
#include <cstddef>
#include <deque>
#include <exception>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "async.hpp"

template <class T>
class Channel {
public:
    explicit Channel(EventLoop& loop) : loop_(loop) {}
    Channel(const Channel&) = delete;  // waiting coroutines point into it
    Channel& operator=(const Channel&) = delete;

    void send(T value) {
        if (waiting_.empty()) {
            values_.push_back(std::move(value));
            return;
        }
        // Hand the value directly to the one who has waited longest. If we put it into the queue and only woke the reader
        // up, somebody else could snatch the value before the loop gets to that reader.
        Awaiter* first = waiting_.front();
        waiting_.pop_front();
        first->value = std::move(value);
        loop_.post(first->handle);
    }

    void close() {
        closed_ = true;
        // Whoever waits, waits because there are no values. So they get nothing, and `value` stays empty.
        for (Awaiter* a : std::exchange(waiting_, {})) loop_.post(a->handle);
    }

    // co_await channel.receive() is a std::optional<T>.
    auto receive() { return Awaiter(*this); }

private:
    struct Awaiter {
        explicit Awaiter(Channel& c) : channel(c) {}

        Channel& channel;
        std::optional<T> value{};
        std::coroutine_handle<> handle{};

        bool await_ready() {
            if (channel.values_.empty()) return channel.closed_;
            value = std::move(channel.values_.front());
            channel.values_.pop_front();
            return true;
        }
        // The awaiter lives in the frame of the waiting coroutine, so its address stays valid while that one is stopped.
        void await_suspend(std::coroutine_handle<> h) {
            handle = h;
            channel.waiting_.push_back(this);
        }
        std::optional<T> await_resume() { return std::move(value); }
    };

    EventLoop& loop_;
    std::deque<T> values_;
    std::deque<Awaiter*> waiting_;
    bool closed_ = false;
};

// What all the parts of one when_all share. It lives in the frame of when_all, which waits until all parts have ended.
template <class T>
struct WhenAllState {
    explicit WhenAllState(std::size_t n) : results(n), errors(n) {}
    std::vector<std::optional<T>> results;
    std::vector<std::exception_ptr> errors;
};

// A free function with parameters instead of a lambda with captures. References are fine here, for a reason that we can
// name: when_all outlives its parts. Without such a reason, use values.
template <class T>
Task<void> when_all_part(Task<T> task, WhenAllState<T>& state, std::size_t index, Channel<int>& finished) {
    try {
        state.results[index] = co_await task;
    } catch (...) {
        state.errors[index] = std::current_exception();
    }
    finished.send(1);
}

template <class T>
Task<std::vector<T>> when_all(EventLoop& loop, std::vector<Task<T>> tasks) {
    WhenAllState<T> state(tasks.size());
    Channel<int> finished(loop);
    for (std::size_t i = 0; i < tasks.size(); ++i) loop.spawn(when_all_part(std::move(tasks[i]), state, i, finished));
    // A counter plus one continuation would be a little faster. The channel we already have.
    for (std::size_t i = 0; i < tasks.size(); ++i) co_await finished.receive();

    std::vector<T> out;
    out.reserve(tasks.size());
    for (std::size_t i = 0; i < state.results.size(); ++i) {
        if (state.errors[i]) std::rethrow_exception(state.errors[i]);
        out.push_back(std::move(*state.results[i]));
    }
    co_return out;
}

// `next` needs no atomic. Between two co_awaits nobody else runs, so ++next can't be interrupted. That is the great comfort
// of a single thread. But never assume that a value is still the same AFTER a co_await.
template <class Out, class In>
Task<int> map_worker(const std::vector<In>& inputs, const std::function<Task<Out>(In)>& f, std::size_t& next,
                     WhenAllState<Out>& state) {
    while (next < inputs.size()) {
        std::size_t i = next++;
        try {
            state.results[i] = co_await f(inputs[i]);
        } catch (...) {
            state.errors[i] = std::current_exception();
        }
    }
    co_return 0;
}

// A thread pool without threads: `limit` workers take the next input as soon as they are free. Splitting the inputs into
// groups of `limit` would be simpler, but then each group waits for its slowest member.
template <class Out, class In>
Task<std::vector<Out>> map_limited(EventLoop& loop, std::vector<In> inputs, int limit, std::function<Task<Out>(In)> f) {
    std::size_t next = 0;
    WhenAllState<Out> state(inputs.size());
    std::vector<Task<int>> workers;
    const std::size_t n = std::min(inputs.size(), static_cast<std::size_t>(std::max(limit, 1)));
    for (std::size_t w = 0; w < n; ++w) workers.push_back(map_worker(inputs, f, next, state));
    co_await when_all(loop, std::move(workers));

    std::vector<Out> out;
    out.reserve(inputs.size());
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        if (state.errors[i]) std::rethrow_exception(state.errors[i]);
        out.push_back(std::move(*state.results[i]));
    }
    co_return out;
}

// What a real library adds: cancelling the others when one fails, timeouts, and channels with a limited size.
