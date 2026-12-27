// asio_coroutines: Waiting without blocking
//
// Handlers cut a program into pieces. With coroutines, asynchronous code reads from
// top to bottom again, like the simple blocking server. `co_await` means: start the
// operation, let the event loop do other work, go on here when it is done.
//
//     asio::awaitable<void> greet(tcp::socket socket) {
//         std::string name;
//         co_await asio::async_read_until(socket, asio::dynamic_buffer(name), '\n', asio::use_awaitable);
//         co_await asio::async_write(socket, asio::buffer("hi " + name), asio::use_awaitable);
//     }                                                     // the socket closes here
//
// Local variables live in the coroutine, so buffers and sockets stay alive while it
// waits. Errors arrive as exceptions (asio::system_error). A coroutine is started with
//
//     asio::co_spawn(executor, greet(std::move(socket)), asio::detached);
//
// `co_await asio::this_coro::executor` gives you the executor of the current one.
//
// Time limits: a timer can be awaited as well, and `||` runs two operations and
// *cancels the loser*:
//
//     using namespace asio::experimental::awaitable_operators;
//     asio::steady_timer timer(executor, 2s);
//     auto result = co_await (read() || timer.async_wait(asio::use_awaitable));
//     if (result.index() == 1) ...            // a std::variant: the timer was first
//
// YOUR TASK: write a server with these commands, one per line:
//
//     add 2 40     answer "42\n" (two numbers of type long, separated by a space)
//     quit         answer "bye\n" and close
//     other text   answer "error\n", the connection stays open
//
// A client that doesn't send a complete line within `idle` gets "timeout\n", and
// the connection is closed. Each new line gets the full time again. Start with
// `read_line`.
//
// Check it:  ./cppling check asio_coroutines
// Stuck?     ./cppling hint asio_coroutines
#pragma once

#include <asio.hpp>
#include <asio/experimental/awaitable_operators.hpp>

#include <chrono>
#include <optional>
#include <sstream>
#include <string>
#include <utility>

using asio::ip::tcp;

// The next line without its '\n', or std::nullopt if it isn't complete in time.
// `buffer` keeps what arrived after the '\n', for the next call. If the client goes
// away, the exception of async_read_until flies on.
inline asio::awaitable<std::optional<std::string>> read_line(tcp::socket& socket, std::string& buffer,
                                                             std::chrono::milliseconds idle) {
    // TODO
    (void)socket;
    (void)buffer;
    (void)idle;
    co_return std::nullopt;
}

// Talks to one client until it quits, leaves or is too slow. A client that leaves is
// normal, so no exception gets out of here.
inline asio::awaitable<void> talk(tcp::socket socket, std::chrono::milliseconds idle) {
    // TODO
    (void)socket;
    (void)idle;
    co_return;
}

// Accepts clients forever. Each of them is served by its own coroutine.
inline asio::awaitable<void> serve(tcp::acceptor acceptor, std::chrono::milliseconds idle) {
    // TODO
    (void)acceptor;
    (void)idle;
    co_return;
}
