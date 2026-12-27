// asio_coroutines: solution
#pragma once

#include <asio.hpp>
#include <asio/experimental/awaitable_operators.hpp>

#include <chrono>
#include <optional>
#include <sstream>
#include <string>
#include <utility>

using asio::ip::tcp;

inline asio::awaitable<std::optional<std::string>> read_line(tcp::socket& socket, std::string& buffer,
                                                             std::chrono::milliseconds idle) {
    using namespace asio::experimental::awaitable_operators;
    asio::steady_timer timer(co_await asio::this_coro::executor, idle);
    // If the buffer already holds a '\n', async_read_until is done without reading.
    auto result = co_await (asio::async_read_until(socket, asio::dynamic_buffer(buffer), '\n', asio::use_awaitable) ||
                            timer.async_wait(asio::use_awaitable));
    if (result.index() == 1) co_return std::nullopt;
    // The number of bytes up to and including the '\n'. More may have arrived already:
    // that stays in the buffer.
    std::size_t length = std::get<0>(result);
    std::string line = buffer.substr(0, length - 1);
    buffer.erase(0, length);
    co_return line;
}

// Pure text in, text out: no socket, so it could be tested alone.
inline std::string answer(const std::string& line) {
    std::istringstream in(line);
    std::string command, rest;
    long a = 0, b = 0;
    // The last part makes sure that nothing follows the two numbers.
    if (in >> command >> a >> b && command == "add" && !(in >> rest)) return std::to_string(a + b) + "\n";
    return "error\n";
}

inline asio::awaitable<void> talk(tcp::socket socket, std::chrono::milliseconds idle) {
    try {
        std::string buffer;
        while (true) {
            auto line = co_await read_line(socket, buffer, idle);
            std::string text = !line ? "timeout\n" : *line == "quit" ? "bye\n" : answer(*line);
            // `text` is a local variable of the coroutine: safe while the write runs.
            co_await asio::async_write(socket, asio::buffer(text), asio::use_awaitable);
            if (!line || *line == "quit") break;
        }
    } catch (const asio::system_error&) {
        // The client has gone. That happens all day long; a real server counts it.
    }
}

inline asio::awaitable<void> serve(tcp::acceptor acceptor, std::chrono::milliseconds idle) {
    while (true) {
        tcp::socket socket = co_await acceptor.async_accept(asio::use_awaitable);
        // Not `co_await talk(...)`: that would serve one client after the other.
        // `talk` takes the socket by value. With a reference, the coroutine would use
        // a variable of this loop that is gone in the next round.
        asio::co_spawn(acceptor.get_executor(), talk(std::move(socket), idle), asio::detached);
    }
}
