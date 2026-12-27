// socket_raii: A socket that cleans up
//
// The operating system represents a socket by a small number, the *file
// descriptor* (fd). You must give it back with `::close(fd)`:
//
//     forget it         the server runs out of descriptors after a few thousand
//                       clients: "Too many open files"
//     do it twice       the number may already belong to somebody else, and you
//                       close a stranger's connection. Very hard to find!
//
// You know the cure: RAII. One object owns the descriptor. Its destructor closes
// it, copying is forbidden, and moving hands the ownership over. -1 means "I own
// nothing". `std::exchange(x, new_value)` helps: it sets x and returns the old value.
//
// (`::close` with two colons in front is the function of the operating system, not
// a member function of your class.)
//
// YOUR TASK: turn Socket into a proper owner, then write `socket_pair`.
//
// Check it:  ./cppling check socket_raii
// Stuck?     ./cppling hint socket_raii
#pragma once

#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <system_error>
#include <utility>

class Socket {
public:
    Socket() = default;                      // owns nothing
    explicit Socket(int fd) : fd_(fd) {}     // takes over fd

    // TODO: destructor, moving, no copying.

    int fd() const { return fd_; }
    explicit operator bool() const { return fd_ >= 0; }

    // Closes the descriptor now, if there is one.
    void reset() {
        // TODO
    }

    // Gives the descriptor away: the caller has to close it from now on.
    int release() {
        // TODO
        return fd_;
    }

private:
    int fd_ = -1;
};

// Two sockets that are connected with each other. AF_UNIX: inside this computer. The system call is
//
//     int fds[2];
//     ::socketpair(domain, SOCK_STREAM, 0, fds)
//
// It returns 0 on success. Otherwise throw a std::system_error with the value of
// errno and std::generic_category().
inline std::pair<Socket, Socket> socket_pair(int domain = AF_UNIX) {
    // TODO
    (void)domain;
    return {};
}
