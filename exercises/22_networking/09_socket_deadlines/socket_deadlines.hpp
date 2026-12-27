// socket_deadlines: The slowest client in the world
//
// A network call without a time limit is a bug: sooner or later the other side stops
// answering, and your program hangs with it.
//
// But a limit per *read* is not enough. An attacker sends one byte every few seconds,
// and each byte starts the clock again. With a few hundred such connections the server
// is busy forever. The attack is called Slowloris, after a very slow animal.
//
//     limit per read:  |--b-->|--y-->|--t-->|--e-->|--s-->| ...    never too late
//     deadline:        |--b----y----t----e--|  time is up, however busy it looks
//
// So compute *one* point in time, the deadline, and give each wait only what is left:
//
//     auto deadline = Clock::now() + limit;
//     auto left = std::chrono::ceil<std::chrono::milliseconds>(deadline - Clock::now());
//
// Connecting needs a limit too. Make the socket non-blocking and call `connect`. It
// fails with EINPROGRESS: "I'm working on it". Then `poll` for POLLOUT. When poll wakes
// up, the attempt has *finished*. It hasn't necessarily *succeeded*: ask with
//
//     int error = 0;
//     socklen_t size = sizeof error;
//     ::getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &size);     // 0 means connected
//
// YOUR TASK: both functions compile and work on a good day. Repair them for the bad ones.
//
// Check it:  ./cppling check socket_deadlines
// Stuck?     ./cppling hint socket_deadlines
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

// Reads one line from the socket. The '\n' is not part of the result.
//  * timeout:  the line wasn't complete after `limit`, counted from the call
//  * closed:   the other side went away before the line was complete
//  * too_long: more than max_length characters without a '\n'
inline std::expected<std::string, ReadError> read_line(int fd, std::size_t max_length, std::chrono::milliseconds limit) {
    std::string line;
    while (true) {
        pollfd p{fd, POLLIN, 0};
        int ready = ::poll(&p, 1, static_cast<int>(limit.count()));
        if (ready == 0) return std::unexpected(ReadError::timeout);
        if (ready < 0) continue;
        char c;
        if (::recv(fd, &c, 1, 0) <= 0) return std::unexpected(ReadError::closed);
        if (c == '\n') return line;
        line += c;
        if (line.size() > max_length) return std::unexpected(ReadError::too_long);
    }
}

// Connects to 127.0.0.1:port. The socket in the result is an ordinary, blocking one.
// If it fails, the result is the error: std::errc::timed_out after `limit`, or
// whatever the system reports, such as std::errc::connection_refused.
inline std::expected<net::Socket, std::error_code> connect_within(std::uint16_t port, std::chrono::milliseconds limit) {
    net::Socket s(::socket(AF_INET, SOCK_STREAM, 0));
    if (!s) return std::unexpected(std::error_code(errno, std::generic_category()));
    net::set_nonblocking(s.fd());
    auto address = net::loopback(port);
    if (::connect(s.fd(), reinterpret_cast<sockaddr*>(&address), sizeof address) != 0) {
        pollfd p{s.fd(), POLLOUT, 0};
        ::poll(&p, 1, static_cast<int>(limit.count()));
    }
    return s;
}
