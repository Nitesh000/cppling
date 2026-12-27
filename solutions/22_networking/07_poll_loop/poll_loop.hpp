// poll_loop: solution
#pragma once

#include <poll.h>

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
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
        // Build the list new each time: simple, and fast enough for hundreds of clients.
        std::vector<pollfd> list{{listener_.fd(), POLLIN, 0}};
        for (const auto& c : clients_) {
            // A production server also stops asking for POLLIN while a client's outbox
            // is very full. This is "backpressure": TCP then slows down the sender.
            short events = c.outbox.empty() ? POLLIN : POLLIN | POLLOUT;
            list.push_back({c.socket.fd(), events, 0});
        }
        int ready = ::poll(list.data(), static_cast<nfds_t>(list.size()), timeout_ms);
        if (ready < 0 && errno == EINTR) return 0;  // a signal: the caller turns the loop again
        if (ready < 0) net::fail("poll");
        if (ready == 0) return 0;

        // Clients first: list[i + 1] belongs to clients_[i] as long as nobody is added
        // or removed. So we only mark the dead ones and erase them afterwards.
        std::vector<bool> dead(clients_.size(), false);
        for (std::size_t i = 0; i < clients_.size(); ++i)
            if (list[i + 1].revents != 0) dead[i] = !serve(clients_[i], list[i + 1].revents);
        for (std::size_t i = clients_.size(); i-- > 0;)
            if (dead[i]) clients_.erase(clients_.begin() + static_cast<std::ptrdiff_t>(i));

        if (list[0].revents & POLLIN) accept_all();
        return ready;
    }

private:
    struct Client {
        net::Socket socket;
        std::string outbox;  // bytes we still have to send
    };

    static bool would_block() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR; }

    void accept_all() {
        // The listener is non-blocking as well: a client may give up between poll and
        // accept, and then a blocking accept would stop the whole server.
        while (true) {
            net::Socket s(::accept(listener_.fd(), nullptr, nullptr));
            if (!s) return;
            net::set_nonblocking(s.fd());
            clients_.push_back({std::move(s), {}});
        }
    }

    // Returns false when the client is gone.
    static bool serve(Client& c, short events) {
        if (events & (POLLIN | POLLHUP | POLLERR)) {
            char buffer[64 * 1024];
            // One recv per turn is fair: a fast client cannot keep us here forever. If
            // more is waiting, poll tells us again.
            ssize_t n = ::recv(c.socket.fd(), buffer, sizeof buffer, 0);
            if (n == 0) return false;
            if (n < 0 && !would_block()) return false;
            if (n > 0) c.outbox.append(buffer, static_cast<std::size_t>(n));
        }
        if (!c.outbox.empty()) {
            // Try at once, most of the time everything fits.
            ssize_t n = ::send(c.socket.fd(), c.outbox.data(), c.outbox.size(), 0);
            if (n < 0 && !would_block()) return false;
            if (n > 0) c.outbox.erase(0, static_cast<std::size_t>(n));
        }
        return true;
    }

    net::Socket listener_;
    std::vector<Client> clients_;
};
