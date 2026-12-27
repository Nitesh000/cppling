#include "sockets_quiz.hpp"

#include <doctest/doctest.h>
#include <poll.h>

#include <chrono>
#include <cstring>
#include <string>
#include <utility>

#include "net.hpp"

namespace {
struct Tcp {
    net::Socket client, server;
};
Tcp tcp_pair() {
    auto listener = net::listen_tcp();
    auto client = net::connect_tcp(net::local_port(listener.fd()));
    net::Socket server(::accept(listener.fd(), nullptr, nullptr));
    net::set_timeout(server.fd(), 2000);
    return {std::move(client), std::move(server)};
}
// Waits (with a limit) until n bytes have arrived, without taking them out.
void wait_for_bytes(int fd, int n) {
    char buffer[100];
    auto end = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (::recv(fd, buffer, sizeof buffer, MSG_PEEK) < n && std::chrono::steady_clock::now() < end) {
    }
}
struct Udp {
    net::Socket from, to;
    void send(const std::string& s) {
        auto a = net::loopback(net::local_port(to.fd()));
        ::sendto(from.fd(), s.data(), s.size(), 0, reinterpret_cast<sockaddr*>(&a), sizeof a);
    }
};
Udp udp_pair() {
    Udp u{net::udp_socket(), net::udp_socket()};
    net::set_timeout(u.to.fd(), 2000);
    return u;
}
int receive(int fd, std::size_t room, int flags = 0) {
    char buffer[100];
    return static_cast<int>(::recv(fd, buffer, room, flags));
}
}  // namespace

TEST_CASE("question 1: two sends, one recv, with TCP") {
    auto p = tcp_pair();
    net::send_all(p.client.fd(), "ab");
    net::send_all(p.client.fd(), "cd");
    wait_for_bytes(p.server.fd(), 4);
    bool right = receive(p.server.fd(), 100) == question1;
    CHECK_MESSAGE(right, "question 1: wrong. Does TCP know where one send ended and the next began?");
}

TEST_CASE("question 2: two packets, one recv, with UDP") {
    auto u = udp_pair();
    u.send("ab");
    u.send("cd");
    bool right = receive(u.to.fd(), 100) == question2;
    CHECK_MESSAGE(right, "question 2: wrong. Think of the postcards");
}

TEST_CASE("question 3: a buffer that is too small for the packet") {
    auto u = udp_pair();
    u.send("0123456789");
    REQUIRE(receive(u.to.fd(), 4) == 4);
    int rest = receive(u.to.fd(), 100, MSG_DONTWAIT);
    bool right = (rest < 0 ? 0 : rest) == question3;
    CHECK_MESSAGE(right, "question 3: wrong. Does UDP keep half a packet for later?");
}

TEST_CASE("question 4: reading after the other side closed") {
    auto p = tcp_pair();
    net::send_all(p.client.fd(), "bye");
    p.client.close();
    REQUIRE(receive(p.server.fd(), 100) == 3);
    bool right = receive(p.server.fd(), 100) == question4;
    CHECK_MESSAGE(right, "question 4: wrong. The end of the stream is not an error. How is it reported?");
}

TEST_CASE("question 5: closing one direction only") {
    auto p = tcp_pair();
    ::shutdown(p.client.fd(), SHUT_WR);
    net::send_all(p.server.fd(), "answer");
    bool right = (receive(p.client.fd(), 100) == 6 ? 1 : 0) == question5;
    CHECK_MESSAGE(right, "question 5: wrong. WR stands for writing. A TCP connection has two directions");
}

TEST_CASE("question 6: the order of bytes") {
    std::uint32_t n = htonl(1);
    unsigned char bytes[4];
    std::memcpy(bytes, &n, 4);
    bool right = bytes[0] == question6;
    CHECK_MESSAGE(right, "question 6: wrong. Which end of the number does the network want first?");
}
