// Socket helpers from the earlier exercises, so you can concentrate on the new idea.
// You don't edit this file.
#pragma once

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace net {

[[noreturn]] inline void fail(const char* what) {
    throw std::system_error(errno, std::generic_category(), what);
}

// Owns one file descriptor and closes it exactly once.
class Socket {
public:
    Socket() = default;
    explicit Socket(int fd) : fd_(fd) {}
    Socket(Socket&& other) noexcept : fd_(std::exchange(other.fd_, -1)) {}
    Socket& operator=(Socket&& other) noexcept {
        std::swap(fd_, other.fd_);
        return *this;
    }
    ~Socket() { close(); }

    int fd() const { return fd_; }
    explicit operator bool() const { return fd_ >= 0; }
    void close() {
        if (fd_ >= 0) ::close(std::exchange(fd_, -1));
    }

private:
    int fd_ = -1;
};

inline sockaddr_in loopback(std::uint16_t port) {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return a;
}

inline std::uint16_t local_port(int fd) {
    sockaddr_in a{};
    socklen_t n = sizeof a;
    if (::getsockname(fd, reinterpret_cast<sockaddr*>(&a), &n) != 0) fail("getsockname");
    return ntohs(a.sin_port);
}

inline void set_nonblocking(int fd) {
    int flags = ::fcntl(fd, F_GETFL, 0);
    if (flags < 0 || ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) != 0) fail("fcntl");
}

// Blocking reads and writes give up after this time (with EAGAIN).
inline void set_timeout(int fd, int milliseconds) {
    timeval t{};
    t.tv_sec = milliseconds / 1000;
    t.tv_usec = (milliseconds % 1000) * 1000;
    ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
    ::setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof t);
}

// Listens on 127.0.0.1. Port 0 lets the system choose: see local_port().
inline Socket listen_tcp(std::uint16_t port = 0) {
    Socket s(::socket(AF_INET, SOCK_STREAM, 0));
    if (!s) fail("socket");
    int on = 1;
    ::setsockopt(s.fd(), SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
    auto a = loopback(port);
    if (::bind(s.fd(), reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) fail("bind");
    if (::listen(s.fd(), 64) != 0) fail("listen");
    return s;
}

inline Socket connect_tcp(std::uint16_t port, int timeout_ms = 3000) {
    Socket s(::socket(AF_INET, SOCK_STREAM, 0));
    if (!s) fail("socket");
    set_timeout(s.fd(), timeout_ms);
    auto a = loopback(port);
    if (::connect(s.fd(), reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) fail("connect");
    return s;
}

inline Socket udp_socket() {
    Socket s(::socket(AF_INET, SOCK_DGRAM, 0));
    if (!s) fail("socket");
    auto a = loopback(0);
    if (::bind(s.fd(), reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) fail("bind");
    return s;
}

inline void send_all(int fd, std::string_view data) {
    while (!data.empty()) {
        ssize_t n = ::send(fd, data.data(), data.size(), 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) fail("send");
        data.remove_prefix(static_cast<std::size_t>(n));
    }
}

// Reads up to and including the next '\n'. Returns what it has when the other
// side closes, or when nothing comes for the socket's timeout.
inline std::string read_line(int fd) {
    std::string line;
    char c;
    while (line.empty() || line.back() != '\n') {
        ssize_t n = ::recv(fd, &c, 1, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        line += c;
    }
    return line;
}

}  // namespace net
