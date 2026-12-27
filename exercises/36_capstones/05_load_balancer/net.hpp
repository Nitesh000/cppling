// The boring parts of sockets. You don't edit this file, but do read it.
#pragma once

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace net {

[[noreturn]] inline void fail(const char* what) { throw std::system_error(errno, std::generic_category(), what); }

// Owns a file descriptor and closes it.
class Fd {
public:
    Fd() = default;
    explicit Fd(int fd) : fd_(fd) {}
    Fd(Fd&& other) noexcept : fd_(std::exchange(other.fd_, -1)) {}
    Fd& operator=(Fd&& other) noexcept {
        std::swap(fd_, other.fd_);
        return *this;
    }
    ~Fd() {
        if (fd_ >= 0) ::close(fd_);
    }
    int get() const { return fd_; }

private:
    int fd_ = -1;
};

// Never wait: if there's nothing to do, the calls below return at once.
inline void set_nonblocking(int fd) {
    if (::fcntl(fd, F_SETFL, ::fcntl(fd, F_GETFL) | O_NONBLOCK) < 0) fail("fcntl");
    ::fcntl(fd, F_SETFD, FD_CLOEXEC);
#ifdef SO_NOSIGPIPE
    int on = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof on);
#endif
}

// Listens on 127.0.0.1 on a free port. local_port tells which one.
inline Fd listen_local() {
    Fd fd(::socket(AF_INET, SOCK_STREAM, 0));
    if (fd.get() < 0) fail("socket");
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (::bind(fd.get(), reinterpret_cast<sockaddr*>(&address), sizeof address) < 0) fail("bind");
    if (::listen(fd.get(), 128) < 0) fail("listen");
    set_nonblocking(fd.get());
    return fd;
}

inline std::uint16_t local_port(const Fd& fd) {
    sockaddr_in address{};
    socklen_t size = sizeof address;
    if (::getsockname(fd.get(), reinterpret_cast<sockaddr*>(&address), &size) < 0) fail("getsockname");
    return ntohs(address.sin_port);
}

// The next waiting client, or nothing.
inline std::optional<Fd> accept_one(const Fd& listener) {
    const int fd = ::accept(listener.get(), nullptr, nullptr);
    if (fd < 0) return std::nullopt;
    set_nonblocking(fd);
    return Fd(fd);
}

// Starts to connect to a port on 127.0.0.1 and returns at once. When poll says
// that the socket is writable, connect_worked tells how it went.
inline Fd start_connect(std::uint16_t port) {
    Fd fd(::socket(AF_INET, SOCK_STREAM, 0));
    if (fd.get() < 0) fail("socket");
    set_nonblocking(fd.get());
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(port);
    // An error here shows up in connect_worked too, so it's ignored.
    [[maybe_unused]] const int result = ::connect(fd.get(), reinterpret_cast<sockaddr*>(&address), sizeof address);
    return fd;
}

inline bool connect_worked(const Fd& fd) {
    int error = 0;
    socklen_t size = sizeof error;
    if (::getsockopt(fd.get(), SOL_SOCKET, SO_ERROR, &error, &size) < 0 || error != 0) return false;
    sockaddr_in address{};
    size = sizeof address;
    return ::getpeername(fd.get(), reinterpret_cast<sockaddr*>(&address), &size) == 0;
}

// again: nothing possible right now. eof: the other side will send no more,
// but may still read. error: the connection is broken.
enum class Io { ok, again, eof, error };

// Appends what has arrived (at most 16 KB) to `buffer`.
inline Io read_some(const Fd& fd, std::string& buffer) {
    char chunk[16384];
    const auto n = ::recv(fd.get(), chunk, sizeof chunk, 0);
    if (n > 0) return buffer.append(chunk, static_cast<std::size_t>(n)), Io::ok;
    if (n == 0) return Io::eof;
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR ? Io::again : Io::error;
}

// Sends the beginning of `buffer`, as much as fits now, and removes that part.
inline Io write_some(const Fd& fd, std::string& buffer) {
#ifdef MSG_NOSIGNAL
    constexpr int flags = MSG_NOSIGNAL;  // no signal if the other side has gone
#else
    constexpr int flags = 0;
#endif
    if (buffer.empty()) return Io::ok;
    const auto n = ::send(fd.get(), buffer.data(), buffer.size(), flags);
    if (n >= 0) return buffer.erase(0, static_cast<std::size_t>(n)), Io::ok;
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR ? Io::again : Io::error;
}

// Tells the other side "I will send no more". Reading still works.
inline void shutdown_write(const Fd& fd) { ::shutdown(fd.get(), SHUT_WR); }

// Wakes a poll() from another thread: poll on fd() for reading.
class Wakeup {
public:
    Wakeup() {
        int fds[2];
        if (::pipe(fds) < 0) fail("pipe");
        read_ = Fd(fds[0]);
        write_ = Fd(fds[1]);
        set_nonblocking(fds[0]);
        set_nonblocking(fds[1]);
    }
    int fd() const { return read_.get(); }
    void notify() const {
        [[maybe_unused]] auto n = ::write(write_.get(), "x", 1);
    }

private:
    Fd read_, write_;
};

}  // namespace net
