#include "asio_coroutines.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <exception>
#include <string>
#include <thread>
#include <vector>

#include "net.hpp"

namespace {
using namespace std::chrono_literals;

// One thread for the event loop. It ends with the test, after ten seconds at the latest.
struct Running {
    asio::io_context io;
    std::uint16_t port = 0;
    std::exception_ptr error;
    std::jthread thread;

    explicit Running(std::chrono::milliseconds idle) {
        tcp::acceptor acceptor(io, {asio::ip::address_v4::loopback(), 0});
        port = acceptor.local_endpoint().port();
        asio::co_spawn(io, serve(std::move(acceptor), idle), asio::detached);
        thread = std::jthread([this] {
            try {
                io.run_for(10s);
            } catch (...) {
                error = std::current_exception();
            }
        });
    }
    ~Running() { stop(); }
    bool stop() {
        io.stop();
        if (thread.joinable()) thread.join();
        return error == nullptr;
    }
    net::Socket client() {
        try {
            return net::connect_tcp(port);
        } catch (const std::system_error&) {
            FAIL("could not connect. Does serve() accept clients, again and again?");
        }
        return {};
    }
};
std::string ask(const net::Socket& s, const std::string& text) {
    try {
        net::send_all(s.fd(), text);
    } catch (const std::system_error&) {
        return "(connection closed)";
    }
    return net::read_line(s.fd());
}
}  // namespace

TEST_CASE("the commands") {
    Running r(5000ms);
    auto c = r.client();
    CHECK(ask(c, "add 2 40\n") == "42\n");
    CHECK(ask(c, "add -5 5\n") == "0\n");
    CHECK(ask(c, "hello\n") == "error\n");
    CHECK(ask(c, "add 1\n") == "error\n");
    CHECK(ask(c, "add 1 2 3\n") == "error\n");
    CHECK(ask(c, "add 1 two\n") == "error\n");
    CHECK(ask(c, "\n") == "error\n");
    CHECK_MESSAGE(ask(c, "add 1 1\n") == "2\n", "after an error the connection stays open");
    CHECK(ask(c, "quit\n") == "bye\n");
    CHECK_MESSAGE(net::read_line(c.fd()) == "", "after \"quit\" the server closes the connection");
}

TEST_CASE("several commands in one packet, and one command in several") {
    Running r(5000ms);
    auto c = r.client();
    CHECK(ask(c, "add 1 1\nadd 2 2\nadd 3") == "2\n");
    CHECK(net::read_line(c.fd()) == "4\n");
    CHECK(ask(c, " 3\n") == "6\n");
}

TEST_CASE("clients don't wait for each other") {
    Running r(5000ms);
    std::vector<net::Socket> all;
    for (int i = 0; i < 10; ++i) all.push_back(r.client());
    for (int i = 9; i >= 0; --i) {
        CAPTURE(i);
        CHECK(ask(all[static_cast<std::size_t>(i)], "add 100 " + std::to_string(i) + "\n") == std::to_string(100 + i) + "\n");
    }
}

TEST_CASE("a client that is too slow gets a timeout") {
    Running r(150ms);
    auto c = r.client();
    CHECK(net::read_line(c.fd()) == "timeout\n");
    CHECK_MESSAGE(net::read_line(c.fd()) == "", "after the timeout the server closes the connection");
    auto half = r.client();
    CHECK_MESSAGE(ask(half, "add 1") == "timeout\n", "half a line is not a line");
}

TEST_CASE("each line gets the full time") {
    Running r(600ms);
    auto c = r.client();
    for (int i = 0; i < 4; ++i) {
        std::this_thread::sleep_for(200ms);
        CHECK(ask(c, "add 1 1\n") == "2\n");
    }
}

TEST_CASE("a client that just leaves harms nobody") {
    Running r(5000ms);
    for (int i = 0; i < 5; ++i) {
        auto c = r.client();
        net::send_all(c.fd(), "add 1");
    }
    auto c = r.client();
    CHECK(ask(c, "add 20 3\n") == "23\n");
    CHECK_MESSAGE(r.stop(), "an exception came out of io.run(): in a real program the server would be gone");
}
