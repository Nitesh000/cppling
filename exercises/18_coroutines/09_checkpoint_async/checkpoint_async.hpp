// checkpoint_async: Checkpoint: a hundred downloads, one thread
//
// Time to put it all together. async.hpp has the Task and the EventLoop from the last exercises, with a simulated clock.
// On top of them you build the tools that every async library offers.
//
//     worker 1 --\                             A channel is a queue for coroutines. If it is empty, the
//     worker 2 ----> [ a | b | c ] ---> reader reader stops, and the next send() wakes it up. No mutex:
//     worker 3 --/                             there is only one thread.
//
// To wake up a coroutine, prefer loop.post(handle) to handle.resume(). It is resumed a moment later by the loop, and not in
// the middle of your own function.
//
// YOUR TASK, in this order:
//   Channel      co_await ch.receive() gives the next value. If there is none, it waits. Values come out in the order in
//                which they went in. If several coroutines wait, the one that has waited longest is served first.
//                After close(), what is left is still delivered, then receive() gives nothing. close() also wakes up
//                everybody who is waiting.
//   when_all     runs all tasks at the same time, waits for all of them, and returns their results in the order of the
//                tasks. If some fail, it still waits for all, then throws the exception of the first one in the list.
//   map_limited  calls f(input) for every input, with at most `limit` running at any moment. As soon as one ends, the next
//                one starts. The results have the order of the inputs. Exceptions as in when_all.
//
// Remember the last exercise: what does a coroutine own, and what does it only refer to?
//
// Check it:  ./cppling check checkpoint_async
// Stuck?     ./cppling hint checkpoint_async

#pragma once

#include <coroutine>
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

    void send(T value) {
        // TODO
    }

    void close() {
        // TODO
    }

    // co_await channel.receive() is a std::optional<T>.
    auto receive() {
        // TODO
        struct Awaiter {
            bool await_ready() { return true; }
            void await_suspend(std::coroutine_handle<>) {}
            std::optional<T> await_resume() { return std::nullopt; }
        };
        return Awaiter{};
    }

private:
    EventLoop& loop_;
};

template <class T>
Task<std::vector<T>> when_all(EventLoop& loop, std::vector<Task<T>> tasks) {
    // TODO
    co_return std::vector<T>{};
}

template <class Out, class In>
Task<std::vector<Out>> map_limited(EventLoop& loop, std::vector<In> inputs, int limit, std::function<Task<Out>(In)> f) {
    // TODO
    co_return std::vector<Out>{};
}
