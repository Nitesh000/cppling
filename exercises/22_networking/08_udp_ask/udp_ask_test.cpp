#include "udp_ask.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>
#include <functional>
#include <mutex>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

namespace {
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

// A server that calls `react(number of the packet, packet, reply)` for each packet.
class UdpServer {
public:
    using Reply = std::function<void(const std::string&)>;
    using React = std::function<void(int, const std::string&, const Reply&)>;

    explicit UdpServer(React react) : react_(std::move(react)), thread_([this](std::stop_token stop) { run(stop); }) {}

    std::uint16_t port() const { return net::local_port(socket_.fd()); }
    std::vector<std::string> packets() {
        std::scoped_lock lock(m_);
        return packets_;
    }

private:
    void run(std::stop_token stop) {
        while (!stop.stop_requested()) {
            pollfd p{socket_.fd(), POLLIN, 0};
            if (::poll(&p, 1, 10) <= 0) continue;
            char buffer[2000];
            sockaddr_in from{};
            socklen_t size = sizeof from;
            auto n = ::recvfrom(socket_.fd(), buffer, sizeof buffer, 0, reinterpret_cast<sockaddr*>(&from), &size);
            if (n < 0) continue;
            int number = 0;
            {
                std::scoped_lock lock(m_);
                packets_.emplace_back(buffer, static_cast<std::size_t>(n));
                number = static_cast<int>(packets_.size());
            }
            react_(number, std::string(buffer, static_cast<std::size_t>(n)), [&](const std::string& s) {
                ::sendto(socket_.fd(), s.data(), s.size(), 0, reinterpret_cast<sockaddr*>(&from), size);
            });
        }
    }
    React react_;
    net::Socket socket_ = net::udp_socket();
    std::mutex m_;
    std::vector<std::string> packets_;
    std::jthread thread_;
};
}  // namespace

TEST_CASE("a question gets its answer") {
    UdpServer server([](int, const std::string&, const auto& reply) { reply("17 it is noon"); });
    CHECK(ask(server.port(), 17, "what time is it?", 3, 2000ms) == "it is noon");
    REQUIRE(server.packets().size() == 1);
    CHECK(server.packets()[0] == "17 what time is it?");
}

TEST_CASE("lost packets are sent again") {
    UdpServer server([](int number, const std::string&, const auto& reply) {
        if (number == 3) reply("5 finally");
    });
    CHECK(ask(server.port(), 5, "hello?", 4, 150ms) == "finally");
    CHECK_MESSAGE(server.packets().size() == 3, "the third packet was answered, so three had to be sent");
}

TEST_CASE("after the last attempt it gives up") {
    UdpServer server([](int, const std::string&, const auto&) {});
    auto start = Clock::now();
    CHECK(ask(server.port(), 5, "hello?", 3, 60ms) == std::nullopt);
    auto took = Clock::now() - start;
    CHECK_MESSAGE(took >= 150ms, "it has to wait for an answer after each packet, also after the last one");
    for (int i = 0; i < 200 && server.packets().size() < 3; ++i) std::this_thread::sleep_for(5ms);
    CHECK_MESSAGE(server.packets().size() == 3, "3 attempts are 3 packets");
}

TEST_CASE("answers to other questions are ignored") {
    UdpServer server([](int, const std::string&, const auto& reply) {
        reply("16 too late");
        reply("nonsense");
        reply("");
        reply("170 the id only starts like ours");
        reply("17 right");
    });
    CHECK(ask(server.port(), 17, "?", 1, 2000ms) == "right");
    CHECK_MESSAGE(server.packets().size() == 1, "a wrong answer is no reason to ask again");
}

TEST_CASE("wrong packets don't make the waiting longer") {
    std::atomic<bool> enough = false;
    UdpServer server([&](int, const std::string&, const auto& reply) {
        for (int i = 0; i < 200 && !enough; ++i) {
            reply("1 noise");
            std::this_thread::sleep_for(10ms);
        }
    });
    auto start = Clock::now();
    CHECK(ask(server.port(), 2, "?", 1, 100ms) == std::nullopt);
    CHECK_MESSAGE(Clock::now() - start < 1000ms, "the timeout of 100 ms counts from the sending, not from the last packet");
    enough = true;
}

TEST_CASE("an empty answer is an answer") {
    UdpServer server([](int, const std::string&, const auto& reply) { reply("9 "); });
    CHECK(ask(server.port(), 9, "?", 1, 2000ms) == "");
}

TEST_CASE("nobody listens on the port") {
    std::uint16_t port;
    {
        auto s = net::udp_socket();
        port = net::local_port(s.fd());
    }
    auto start = Clock::now();
    CHECK(ask(port, 1, "anybody?", 3, 50ms) == std::nullopt);
    CHECK_MESSAGE(Clock::now() - start >= 120ms, "wait before each new attempt, or all of them are used up in a moment");
}
