// asio_lifetime: Bug hunt: the session that died too early
//
// Asio is the best known networking library for C++ (as Boost.Asio, too). It has an
// event loop, the `io_context`, and *asynchronous* operations: you start one and pass a
// function, a *handler*, to be called when it is done.
//
//     socket.async_read_some(asio::buffer(data), [](std::error_code error, std::size_t n) {
//         // runs later, from io.run()
//     });
//     // here, right away, nothing has been read yet
//
// "Later" is the difficult word. When the handler runs, the function that started it
// has returned long ago. Two questions decide between a working server and a crash:
//
//     1. Is the object still alive that the handler uses?
//     2. Is the memory still alive that the operation reads from or writes to?
//        (asio::buffer copies nothing! It only remembers a pointer and a size.)
//
// The usual answer to the first is std::enable_shared_from_this: an object that a
// std::shared_ptr owns can hand out more shared_ptrs to itself with
// `shared_from_this()`. A copy of it stored in a lambda keeps the object alive for as
// long as the lambda exists.
//
// YOUR TASK: this server answers each line with the line in capital letters. It
// compiles, but it crashes, or it answers nonsense. Make it safe. A session should live
// as long as one of its operations is running, and not longer: no global list, no
// `new` without an owner.
//
// Check it:  ./cppling check asio_lifetime
// Stuck?     ./cppling hint asio_lifetime
#pragma once

#include <asio.hpp>

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <istream>
#include <memory>
#include <string>
#include <system_error>
#include <utility>

class Session {
public:
    explicit Session(asio::ip::tcp::socket socket) : socket_(std::move(socket)) { ++alive; }
    ~Session() { --alive; }
    Session(const Session&) = delete;

    void start() { read(); }

    static inline int alive = 0;  // for the tests

private:
    void read() {
        asio::async_read_until(socket_, input_, '\n', [this](std::error_code error, std::size_t) {
            if (error) return;  // the client has gone
            std::string line;
            std::istream stream(&input_);
            std::getline(stream, line);
            answer(line);
        });
    }

    void answer(const std::string& line) {
        std::string text;
        for (unsigned char c : line) text += static_cast<char>(std::toupper(c));
        text += '\n';
        asio::async_write(socket_, asio::buffer(text), [this](std::error_code error, std::size_t) {
            if (!error) read();
        });
    }

    asio::ip::tcp::socket socket_;
    asio::streambuf input_;
};

class Server {
public:
    explicit Server(asio::io_context& io) : acceptor_(io, {asio::ip::address_v4::loopback(), 0}) { accept(); }

    std::uint16_t port() const { return acceptor_.local_endpoint().port(); }
    void stop() { acceptor_.close(); }

private:
    void accept() {
        acceptor_.async_accept([this](std::error_code error, asio::ip::tcp::socket socket) {
            if (error) return;  // stop() was called
            auto session = std::make_unique<Session>(std::move(socket));
            session->start();
            accept();
        });
    }

    asio::ip::tcp::acceptor acceptor_;
};
