#include "asio_lifetime.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <string>
#include <thread>
#include <vector>

#include "net.hpp"

namespace {
// Runs the event loop in a thread, for ten seconds at most.
struct Running {
    asio::io_context io;
    Server server{io};
    std::uint16_t port = server.port();
    std::jthread thread{[this] { io.run_for(std::chrono::seconds(10)); }};

    // Stops accepting and waits until the loop has nothing left to do.
    bool finish() {
        asio::post(io, [this] { server.stop(); });
        thread.join();
        return Session::alive == 0;
    }
};
}  // namespace

TEST_CASE("a client gets its line back in capital letters") {
    Running r;
    {
        auto client = net::connect_tcp(r.port);
        net::send_all(client.fd(), "hello\n");
        CHECK(net::read_line(client.fd()) == "HELLO\n");
        net::send_all(client.fd(), "a second line, long enough to need memory from the heap\n");
        CHECK(net::read_line(client.fd()) == "A SECOND LINE, LONG ENOUGH TO NEED MEMORY FROM THE HEAP\n");
    }
    CHECK_MESSAGE(r.finish(), "the client has gone, but its session still exists: " << Session::alive);
}

TEST_CASE("several clients at once") {
    Running r;
    {
        std::vector<net::Socket> clients;
        for (int i = 0; i < 10; ++i) clients.push_back(net::connect_tcp(r.port));
        for (auto& c : clients) net::send_all(c.fd(), "from " + std::to_string(&c - clients.data()) + "\n");
        for (auto& c : clients) CHECK(net::read_line(c.fd()) == "FROM " + std::to_string(&c - clients.data()) + "\n");
    }
    CHECK_MESSAGE(r.finish(), "sessions that still exist: " << Session::alive);
}

TEST_CASE("a big line, sent back in many small steps") {
    Running r;
    {
        auto client = net::connect_tcp(r.port);
        std::string line(3'000'000, 'x');
        std::jthread sender([&] { net::send_all(client.fd(), line + "\n"); });
        std::string got;
        char buffer[65536];
        while (got.size() < line.size() + 1) {
            auto n = ::recv(client.fd(), buffer, sizeof buffer, 0);
            if (n <= 0) break;
            got.append(buffer, static_cast<std::size_t>(n));
        }
        CHECK(got.size() == line.size() + 1);
        CHECK_MESSAGE(got == std::string(line.size(), 'X') + "\n", "the answer arrived damaged");
    }
    CHECK(r.finish());
}

TEST_CASE("two lines in one packet get two answers") {
    Running r;
    {
        auto client = net::connect_tcp(r.port);
        net::send_all(client.fd(), "one\ntwo\n");
        CHECK(net::read_line(client.fd()) == "ONE\n");
        CHECK(net::read_line(client.fd()) == "TWO\n");
    }
    CHECK(r.finish());
}
