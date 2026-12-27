// asio_lifetime: solution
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

class Session : public std::enable_shared_from_this<Session> {
public:
    explicit Session(asio::ip::tcp::socket socket) : socket_(std::move(socket)) { ++alive; }
    ~Session() { --alive; }
    Session(const Session&) = delete;

    void start() { read(); }

    static inline int alive = 0;  // for the tests

private:
    void read() {
        // `self` is never used by name. It is there to keep this object alive: the
        // handler owns a share, and Asio keeps the handler until the operation is done.
        // When no operation is left, the last share goes, and the session with it.
        asio::async_read_until(socket_, input_, '\n', [this, self = shared_from_this()](std::error_code error, std::size_t) {
            if (error) return;  // the client has gone: nothing is started, `self` ends here
            std::string line;
            std::istream stream(&input_);
            std::getline(stream, line);
            answer(line);
        });
    }

    void answer(const std::string& line) {
        // A local string would be destroyed when this function returns, while Asio is
        // still sending from it. As a member it lives as long as the session. That is
        // enough, because we never start a second write before the first has finished.
        output_.clear();
        for (unsigned char c : line) output_ += static_cast<char>(std::toupper(c));
        output_ += '\n';
        asio::async_write(socket_, asio::buffer(output_), [this, self = shared_from_this()](std::error_code error, std::size_t) {
            if (!error) read();
        });
    }

    asio::ip::tcp::socket socket_;
    asio::streambuf input_;
    std::string output_;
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
            // It has to be a shared_ptr: without one, shared_from_this() throws
            // std::bad_weak_ptr. That is also why start() isn't called in the constructor.
            std::make_shared<Session>(std::move(socket))->start();
            accept();
        });
    }

    asio::ip::tcp::acceptor acceptor_;
};

// The other common way: allocate the text with std::make_shared<std::string> and
// capture that in the handler. Useful when several writes are waiting in a queue.
// With coroutines, in the next exercise, all of this gets much simpler: the local
// variables of a coroutine survive while it waits.
