// tcp_echo: solution
#pragma once

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <system_error>

#include "socket.hpp"

[[noreturn]] inline void fail(const char* what) {
    throw std::system_error(errno, std::generic_category(), what);
}

inline sockaddr_in loopback(std::uint16_t port) {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return a;
}

struct Listener {
    Socket socket;
    std::uint16_t port = 0;
};

inline Listener listen_on_loopback() {
    // The Socket owns the descriptor at once, so every `fail` below cleans up.
    Socket s(::socket(AF_INET, SOCK_STREAM, 0));
    if (!s) fail("socket");
    // A server with a fixed port also sets SO_REUSEADDR here. Without it, a restart
    // fails for a minute with "Address already in use".
    sockaddr_in a = loopback(0);
    if (::bind(s.fd(), reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) fail("bind");
    // 128 clients may wait until we accept them.
    if (::listen(s.fd(), 128) != 0) fail("listen");
    socklen_t size = sizeof a;
    if (::getsockname(s.fd(), reinterpret_cast<sockaddr*>(&a), &size) != 0) fail("getsockname");
    return {std::move(s), ntohs(a.sin_port)};
}

inline Socket connect_to(std::uint16_t port) {
    Socket s(::socket(AF_INET, SOCK_STREAM, 0));
    if (!s) fail("socket");
    sockaddr_in a = loopback(port);
    if (::connect(s.fd(), reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) fail("connect");
    return s;
}

inline void send_all(int fd, std::string_view data) {
    while (!data.empty()) {
        ssize_t n = ::send(fd, data.data(), data.size(), 0);
        // EINTR: a signal interrupted the call before anything was sent. Not an error.
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) fail("send");
        data.remove_prefix(static_cast<std::size_t>(n));
    }
    // Sending to a closed connection also raises the signal SIGPIPE, which ends the
    // program. Servers switch it off at the start: signal(SIGPIPE, SIG_IGN).
}

inline std::size_t serve_one_client(const Listener& listener) {
    // The listening socket stays open for the next client. We talk on a new one.
    Socket client(::accept(listener.socket.fd(), nullptr, nullptr));
    if (!client) fail("accept");
    char buffer[16 * 1024];
    std::size_t total = 0;
    for (;;) {
        ssize_t n = ::recv(client.fd(), buffer, sizeof buffer, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) fail("recv");
        if (n == 0) return total;  // the client has finished
        // Only the n bytes that arrived. The rest of the buffer is old data.
        send_all(client.fd(), {buffer, static_cast<std::size_t>(n)});
        total += static_cast<std::size_t>(n);
    }
}

// One client at a time is a poor server: the second one waits until the first has
// gone. A thread per client is the easy way out, the poll loop two exercises on is
// the way of servers with thousands of clients.
