// socket_deadlines: solution
#pragma once

#include <poll.h>

#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <system_error>

#include "net.hpp"

enum class ReadError { timeout, closed, too_long };

using Clock = std::chrono::steady_clock;

// Waits until the socket is ready or the deadline has passed. The one place that
// computes the time left, for reading and for connecting. A signal (EINTR) just turns
// the loop once more, and the deadline stays where it is.
inline bool wait_until(int fd, short events, Clock::time_point deadline) {
    while (true) {
        // ceil, so that 0.3 ms don't become 0, which would be a busy loop.
        auto left = std::chrono::ceil<std::chrono::milliseconds>(deadline - Clock::now());
        if (left.count() <= 0) return false;
        pollfd p{fd, events, 0};
        if (::poll(&p, 1, static_cast<int>(left.count())) > 0) return true;
    }
}

inline std::expected<std::string, ReadError> read_line(int fd, std::size_t max_length, std::chrono::milliseconds limit) {
    const auto deadline = Clock::now() + limit;
    std::string line;
    while (true) {
        if (!wait_until(fd, POLLIN, deadline)) return std::unexpected(ReadError::timeout);
        // One system call per byte is slow. A real connection class reads big pieces
        // into a buffer and keeps what comes after the '\n' for the next call.
        char c;
        ssize_t n = ::recv(fd, &c, 1, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return std::unexpected(ReadError::closed);
        if (c == '\n') return line;
        line += c;
        if (line.size() > max_length) return std::unexpected(ReadError::too_long);
    }
}

inline std::expected<net::Socket, std::error_code> connect_within(std::uint16_t port, std::chrono::milliseconds limit) {
    const auto deadline = Clock::now() + limit;
    auto error = [](int code) { return std::unexpected(std::error_code(code, std::generic_category())); };

    net::Socket s(::socket(AF_INET, SOCK_STREAM, 0));
    if (!s) return error(errno);
    const int flags = ::fcntl(s.fd(), F_GETFL, 0);
    net::set_nonblocking(s.fd());

    auto address = net::loopback(port);
    if (::connect(s.fd(), reinterpret_cast<sockaddr*>(&address), sizeof address) != 0) {
        // Only EINPROGRESS means "wait". Everything else is a result already.
        if (errno != EINPROGRESS) return error(errno);
        if (!wait_until(s.fd(), POLLOUT, deadline)) return error(ETIMEDOUT);
        int result = 0;
        socklen_t size = sizeof result;
        if (::getsockopt(s.fd(), SOL_SOCKET, SO_ERROR, &result, &size) != 0) return error(errno);
        if (result != 0) return error(result);
    }
    // Put the flags back as they were: nobody expects a socket that never waits.
    if (::fcntl(s.fd(), F_SETFL, flags) != 0) return error(errno);
    return s;
}

// The same idea on a larger scale: a request that passes through five services
// carries its deadline with it, and nobody works on an answer that comes too late.
