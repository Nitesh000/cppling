// poll_loop: One thread, many clients
//
// `recv` waits until something arrives. With one client that is fine. With a
// thousand, you would need a thousand threads, each of them waiting. The other way:
// ask the system to watch *all* sockets, and sleep until any of them is ready.
//
//     pollfd list[] = {{.fd = a, .events = POLLIN,            .revents = 0},
//                      {.fd = b, .events = POLLIN | POLLOUT,  .revents = 0}};
//     int ready = ::poll(list, 2, timeout_ms);     // 0: nothing happened in time
//     if (list[0].revents & POLLIN) ...            // a has something to read
//
//     POLLIN    recv (or accept, for a listening socket) won't block
//     POLLOUT   send won't block
//     POLLHUP, POLLERR   the connection is gone. They are reported even if you didn't
//                        ask for them. Just call recv: it tells you what happened.
//
// This is an *event loop*. nginx, Redis and Node.js are built around one (with
// epoll or kqueue, which are faster than poll for very many sockets).
//
// One rule: never block! A client that doesn't read its answers would stop everybody
// else. So the sockets are *non-blocking*: `send` takes what fits and otherwise fails
// with EAGAIN. What is left goes into the client's outbox, and we ask for POLLOUT
// only while the outbox isn't empty. (Why not always? A socket is nearly always
// writable, so poll would return at once, forever.)
//
// YOUR TASK: write `run_once`. The members are ready, add others if you need them.
//
// Check it:  ./cppling check poll_loop
// Stuck?     ./cppling hint poll_loop
#pragma once

#include <poll.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "net.hpp"  // net::Socket, net::set_nonblocking, ...

// Sends every client's bytes back to it.
class EchoServer {
public:
    EchoServer() : listener_(net::listen_tcp()) { net::set_nonblocking(listener_.fd()); }

    std::uint16_t port() const { return net::local_port(listener_.fd()); }
    std::size_t clients() const { return clients_.size(); }

    // Waits up to timeout_ms for something to happen, handles all that is ready and
    // returns the number of sockets that were ready.
    //  * New clients are accepted and made non-blocking.
    //  * Clients that have closed (recv returns 0) or failed are removed. If a client
    //    has only finished sending, that is the end as well. Keep it simple.
    int run_once(int timeout_ms) {
        // TODO
        (void)timeout_ms;
        return 0;
    }

private:
    struct Client {
        net::Socket socket;
        std::string outbox;  // bytes we still have to send
    };
    net::Socket listener_;
    std::vector<Client> clients_;
};
