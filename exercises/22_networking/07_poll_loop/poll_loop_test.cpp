#include "poll_loop.hpp"

#include <doctest/doctest.h>
#include <signal.h>

#include <chrono>
#include <functional>
#include <string>
#include <vector>

namespace {
[[maybe_unused]] const auto ignored = ::signal(SIGPIPE, SIG_IGN);
using Clock = std::chrono::steady_clock;

// Turns the loop until the condition holds, for three seconds at most.
bool run_until(EchoServer& server, const std::function<bool()>& done) {
    static bool patient = true;  // after the first failure, don't make the learner wait
    auto end = Clock::now() + std::chrono::milliseconds(patient ? 3000 : 100);
    while (Clock::now() < end) {
        if (done()) return true;
        server.run_once(5);
    }
    return patient = done();
}
// Reads what is there, without waiting.
std::string available(int fd) {
    std::string s;
    char buffer[65536];
    for (ssize_t n; (n = ::recv(fd, buffer, sizeof buffer, MSG_DONTWAIT)) > 0;) s.append(buffer, static_cast<std::size_t>(n));
    return s;
}
bool echoes(EchoServer& server, int fd, const std::string& text) {
    net::send_all(fd, text);
    std::string got;
    return run_until(server, [&] {
        got += available(fd);
        return got.size() >= text.size();
    }) && got == text;
}
}  // namespace

TEST_CASE("nothing happens: run_once returns 0 after the timeout") {
    EchoServer server;
    auto start = Clock::now();
    CHECK(server.run_once(50) == 0);
    CHECK_MESSAGE(Clock::now() - start >= std::chrono::milliseconds(40), "it returned at once instead of waiting: a busy loop");
}

TEST_CASE("clients are accepted, and forgotten when they leave") {
    EchoServer server;
    std::vector<net::Socket> all;
    for (int i = 0; i < 5; ++i) all.push_back(net::connect_tcp(server.port()));
    CHECK(run_until(server, [&] { return server.clients() == 5; }));
    all.erase(all.begin() + 1, all.begin() + 3);
    CHECK_MESSAGE(run_until(server, [&] { return server.clients() == 3; }), "two of five clients left, the server knows " << server.clients());
    all.clear();
    CHECK(run_until(server, [&] { return server.clients() == 0; }));
}

TEST_CASE("everybody gets their own bytes back") {
    EchoServer server;
    std::vector<net::Socket> all;
    for (int i = 0; i < 20; ++i) all.push_back(net::connect_tcp(server.port()));
    for (int i = 0; i < 20; ++i) net::send_all(all[static_cast<std::size_t>(i)].fd(), "I am " + std::to_string(i));
    for (int i = 0; i < 20; ++i) {
        CAPTURE(i);
        std::string got, expected = "I am " + std::to_string(i);
        run_until(server, [&] { return (got += available(all[static_cast<std::size_t>(i)].fd())).size() >= expected.size(); });
        CHECK(got == expected);
    }
}

TEST_CASE("a silent client doesn't stop the others") {
    EchoServer server;
    auto silent = net::connect_tcp(server.port());
    auto lively = net::connect_tcp(server.port());
    CHECK(echoes(server, lively.fd(), "hello"));
    CHECK(echoes(server, lively.fd(), "again"));
}

TEST_CASE("a client that never reads doesn't stop the others, and loses nothing") {
    EchoServer server;
    auto greedy = net::connect_tcp(server.port());
    auto other = net::connect_tcp(server.port());
    REQUIRE(run_until(server, [&] { return server.clients() == 2; }));

    std::string big;
    for (int i = 0; big.size() < 12'000'000; ++i) big += std::to_string(i) + " ";
    net::set_nonblocking(greedy.fd());
    std::size_t sent = 0;
    auto send_some = [&] {
        while (sent < big.size()) {
            auto n = ::send(greedy.fd(), big.data() + sent, big.size() - sent, 0);
            if (n <= 0) break;
            sent += static_cast<std::size_t>(n);
        }
        return sent == big.size();
    };
    REQUIRE_MESSAGE(run_until(server, send_some), "the server stopped reading");
    CHECK_MESSAGE(echoes(server, other.fd(), "still alive?"), "one client that doesn't read blocks everybody");

    std::string got;
    run_until(server, [&] { return (got += available(greedy.fd())).size() >= big.size(); });
    CHECK(got.size() == big.size());
    CHECK_MESSAGE(got == big, "the bytes came back changed");

    int busy = 0;
    for (int i = 0; i < 20; ++i) busy += server.run_once(1);
    CHECK_MESSAGE(busy < 5, "nothing is left to do, but poll keeps waking up. Which events do you ask for?");
}
