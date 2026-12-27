#include "socket_deadlines.hpp"

#include <doctest/doctest.h>
#include <signal.h>

#include <chrono>
#include <string>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

namespace {
[[maybe_unused]] const auto ignored = ::signal(SIGPIPE, SIG_IGN);
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

std::pair<net::Socket, net::Socket> connected() {
    auto listener = net::listen_tcp();
    auto client = net::connect_tcp(net::local_port(listener.fd()));
    return {std::move(client), net::Socket(::accept(listener.fd(), nullptr, nullptr))};
}
std::string describe(const std::expected<std::string, ReadError>& r) {
    if (r) return "line: " + *r;
    switch (r.error()) {
        case ReadError::timeout: return "timeout";
        case ReadError::closed: return "closed";
        case ReadError::too_long: return "too_long";
    }
    return "?";
}
}  // namespace

TEST_CASE("lines are read one after the other") {
    auto [client, server] = connected();
    net::send_all(client.fd(), "first\n\nthird\n");
    CHECK(describe(read_line(server.fd(), 100, 1000ms)) == "line: first");
    CHECK(describe(read_line(server.fd(), 100, 1000ms)) == "line: ");
    CHECK(describe(read_line(server.fd(), 100, 1000ms)) == "line: third");
}

TEST_CASE("silence ends with a timeout") {
    auto [client, server] = connected();
    CHECK(describe(read_line(server.fd(), 100, 50ms)) == "timeout");
}

TEST_CASE("a slow client that sends a byte now and then runs into the deadline") {
    auto [client, server] = connected();
    std::jthread slow([fd = client.fd()] {
        // 80 bytes in about 1.6 seconds, then the end of the line
        for (int i = 0; i < 80; ++i) {
            if (::send(fd, "x", 1, 0) < 0) return;
            std::this_thread::sleep_for(20ms);
        }
        (void)::send(fd, "\n", 1, 0);
    });
    auto start = Clock::now();
    CHECK_MESSAGE(describe(read_line(server.fd(), 1000, 200ms)) == "timeout", "every byte started the clock again");
    CHECK(Clock::now() - start < 1200ms);
}

TEST_CASE("a client that goes away in the middle of a line") {
    auto [client, server] = connected();
    net::send_all(client.fd(), "hal");
    client.close();
    CHECK(describe(read_line(server.fd(), 100, 1000ms)) == "closed");
}

TEST_CASE("the length of a line is limited") {
    auto [client, server] = connected();
    net::send_all(client.fd(), "12345\n123456\n");
    CHECK(describe(read_line(server.fd(), 5, 1000ms)) == "line: 12345");
    CHECK(describe(read_line(server.fd(), 5, 1000ms)) == "too_long");
}

TEST_CASE("connecting works, and the socket is blocking again") {
    auto listener = net::listen_tcp();
    auto s = connect_within(net::local_port(listener.fd()), 2000ms);
    REQUIRE(s.has_value());
    CHECK_MESSAGE((::fcntl(s->fd(), F_GETFL, 0) & O_NONBLOCK) == 0, "the caller expects an ordinary, blocking socket");
    net::Socket server(::accept(listener.fd(), nullptr, nullptr));
    net::send_all(s->fd(), "hi\n");
    CHECK(describe(read_line(server.fd(), 100, 1000ms)) == "line: hi");
}

TEST_CASE("a refused connection is reported") {
    std::uint16_t port;
    {
        auto listener = net::listen_tcp();
        port = net::local_port(listener.fd());
    }
    auto s = connect_within(port, 2000ms);
    REQUIRE_MESSAGE(!s.has_value(), "nobody listens on this port, and still it says \"connected\"");
    CHECK_MESSAGE(s.error() == std::errc::connection_refused, "got: " << s.error().message());
}

#ifdef __linux__
TEST_CASE("a server that doesn't answer runs into the limit") {
    // Nobody accepts here, and the waiting line has room for very few. Linux then
    // simply ignores new connections.
    net::Socket full(::socket(AF_INET, SOCK_STREAM, 0));
    auto a = net::loopback(0);
    REQUIRE(::bind(full.fd(), reinterpret_cast<sockaddr*>(&a), sizeof a) == 0);
    REQUIRE(::listen(full.fd(), 0) == 0);
    auto port = net::local_port(full.fd());
    std::vector<net::Socket> waiting;
    for (int i = 0; i < 4; ++i) {
        waiting.emplace_back(::socket(AF_INET, SOCK_STREAM, 0));
        net::set_nonblocking(waiting.back().fd());
        auto to = net::loopback(port);
        (void)::connect(waiting.back().fd(), reinterpret_cast<sockaddr*>(&to), sizeof to);
    }
    auto s = connect_within(port, 100ms);
    REQUIRE_MESSAGE(!s.has_value(), "the server never answered, and still it says \"connected\"");
    CHECK_MESSAGE(s.error() == std::errc::timed_out, "got: " << s.error().message());
}
#endif
