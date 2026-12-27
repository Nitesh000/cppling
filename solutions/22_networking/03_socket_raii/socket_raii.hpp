// socket_raii: solution
#pragma once

#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <system_error>
#include <utility>

class Socket {
public:
    Socket() = default;
    explicit Socket(int fd) : fd_(fd) {}

    // Declaring the move operations already removes the copying ones. Writing
    // `= delete` as well says it aloud and gives a nicer compiler message.
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    // noexcept, so std::vector moves sockets when it grows.
    Socket(Socket&& other) noexcept : fd_(other.release()) {}

    Socket& operator=(Socket&& other) noexcept {
        // Take first, close second. For `a = std::move(a)` the temporary holds the
        // descriptor while reset() finds nothing, so nothing is lost.
        int taken = other.release();
        reset();
        fd_ = taken;
        return *this;
    }

    ~Socket() { reset(); }

    int fd() const { return fd_; }
    explicit operator bool() const { return fd_ >= 0; }

    void reset() {
        // fd_ is -1 *before* the call, so nothing can close it twice. The result of
        // close is ignored: on Linux the descriptor is gone even after an error,
        // and trying again could hit a stranger.
        if (fd_ >= 0) ::close(release());
    }

    int release() { return std::exchange(fd_, -1); }

private:
    int fd_ = -1;
};

inline std::pair<Socket, Socket> socket_pair(int domain = AF_UNIX) {
    int fds[2];
    if (::socketpair(domain, SOCK_STREAM, 0, fds) != 0)
        throw std::system_error(errno, std::generic_category(), "socketpair");
    // From here on, both descriptors have an owner.
    return {Socket(fds[0]), Socket(fds[1])};
}

// Alternatives: std::unique_ptr with a deleter works for pointers, not nicely for
// ints. Asio brings its own socket class. Many code bases have a class exactly like
// this one, often called UniqueFd or ScopedFd.
