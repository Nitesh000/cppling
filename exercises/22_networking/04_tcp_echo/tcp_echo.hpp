// tcp_echo: Your first server
//
// Every TCP conversation starts with the same few system calls:
//
//     server                              client
//     socket()   a new socket             socket()
//     bind()     choose address + port       |
//     listen()   ready for clients           |
//     accept() <------------------------  connect()
//        |       a NEW socket, only          |
//        |       for this client             |
//     recv()  <--------- bytes ---------  send()
//     send()  ---------- bytes -------->  recv()
//     recv() == 0  <----- the end ------  shutdown(SHUT_WR) or close()
//
// Addresses go in a `sockaddr_in`. The port must be in network byte order (htons),
// and the C interface wants the address as a `sockaddr*`:
//
//     sockaddr_in a = loopback(8080);
//     ::connect(fd, reinterpret_cast<sockaddr*>(&a), sizeof a)
//
// 127.0.0.1, the *loopback*, is your own computer. Port 0 means "any free port";
// `getsockname` then tells which one you got. Nearly all calls return -1 for an
// error. And remember: `send` may take only a part of your data. It returns how much.
//
// YOUR TASK: write the four functions. Throw a std::system_error (`fail` does that)
// if a system call fails.
//
// Check it:  ./cppling check tcp_echo
// Stuck?     ./cppling hint tcp_echo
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

// Listens on 127.0.0.1, on a free port that the system chooses.
inline Listener listen_on_loopback() {
    // TODO: socket, bind, listen, getsockname
    return {};
}

// Connects to 127.0.0.1:port.
inline Socket connect_to(std::uint16_t port) {
    // TODO
    (void)port;
    return {};
}

// Sends everything, however many calls it takes.
inline void send_all(int fd, std::string_view data) {
    // TODO
    (void)fd;
    (void)data;
}

// Accepts one client and sends every byte back to it, until the client has
// finished sending. Returns the number of bytes echoed.
inline std::size_t serve_one_client(const Listener& listener) {
    // TODO
    (void)listener;
    return 0;
}
