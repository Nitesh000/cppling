#include "tcp_echo.hpp"

#include <doctest/doctest.h>
#include <signal.h>
#include <sys/time.h>

#include <future>
#include <string>
#include <system_error>
#include <thread>

namespace {
// Writing to a closed connection must give an error, not end the whole program.
[[maybe_unused]] const auto ignored = ::signal(SIGPIPE, SIG_IGN);

void limit(int fd) {
    timeval t{};
    t.tv_sec = 2;
    ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
    ::setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof t);
}
std::string receive_all(int fd) {
    std::string all;
    char buffer[4096];
    for (ssize_t n; (n = ::recv(fd, buffer, sizeof buffer, 0)) > 0;) all.append(buffer, static_cast<std::size_t>(n));
    return all;
}
std::string conversation(const std::string& text, std::size_t& counted) {
    auto listener = listen_on_loopback();
    REQUIRE_MESSAGE(static_cast<bool>(listener.socket), "listen_on_loopback returned no socket");
    limit(listener.socket.fd());  // accept gives up after a while
    auto server = std::async(std::launch::async, [&] { return serve_one_client(listener); });
    std::string answer;
    {
        auto client = connect_to(listener.port);
        limit(client.fd());
        std::jthread sender([&] {
            try {
                send_all(client.fd(), text);
            } catch (const std::exception&) {
            }
            ::shutdown(client.fd(), SHUT_WR);
        });
        answer = receive_all(client.fd());
    }
    counted = server.get();
    return answer;
}
}  // namespace

TEST_CASE("the system chooses a free port") {
    auto a = listen_on_loopback();
    auto b = listen_on_loopback();
    REQUIRE(static_cast<bool>(a.socket));
    CHECK_MESSAGE(a.port != 0, "ask the system which port it chose");
    CHECK(a.port != b.port);
}

TEST_CASE("a client can connect") {
    auto l = listen_on_loopback();
    REQUIRE(static_cast<bool>(l.socket));
    auto client = connect_to(l.port);
    REQUIRE_MESSAGE(static_cast<bool>(client), "connect_to returned no socket");
    sockaddr_in peer{};
    socklen_t n = sizeof peer;
    REQUIRE_MESSAGE(::getpeername(client.fd(), reinterpret_cast<sockaddr*>(&peer), &n) == 0, "the socket is not connected");
    CHECK(ntohs(peer.sin_port) == l.port);
}

TEST_CASE("connecting to a port where nobody listens is an error") {
    std::uint16_t port;
    {
        auto l = listen_on_loopback();
        port = l.port;
    }
    CHECK_THROWS_AS(connect_to(port), std::system_error);
}

TEST_CASE("the server sends back what it gets") {
    std::size_t counted = 0;
    CHECK(conversation("hello", counted) == "hello");
    CHECK(counted == 5);
}

TEST_CASE("a client that says nothing gets nothing") {
    std::size_t counted = 1;
    CHECK(conversation("", counted) == "");
    CHECK(counted == 0);
}

TEST_CASE("three million bytes arrive complete and in order") {
    std::string big;
    for (int i = 0; big.size() < 3'000'000; ++i) big += std::to_string(i) + ",";
    std::size_t counted = 0;
    auto answer = conversation(big, counted);
    CHECK(answer.size() == big.size());
    CHECK_MESSAGE(answer == big, "the bytes came back changed");
    CHECK(counted == big.size());
}

TEST_CASE("sending into a closed connection is reported") {
    int fds[2];
    REQUIRE(::socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0);
    Socket a(fds[0]);
    { Socket b(fds[1]); }
    CHECK_THROWS_AS(send_all(a.fd(), "anybody there?"), std::system_error);
}
