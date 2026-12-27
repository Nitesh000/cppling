// udp_ask: solution
#pragma once

#include <poll.h>

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <thread>

#include "net.hpp"

inline std::optional<std::string> ask(std::uint16_t port, std::uint32_t id, std::string_view question, int attempts,
                                      std::chrono::milliseconds timeout) {
    // Always the steady clock for waiting: the system clock may jump.
    using Clock = std::chrono::steady_clock;

    auto socket = net::udp_socket();
    auto server = net::loopback(port);
    if (::connect(socket.fd(), reinterpret_cast<sockaddr*>(&server), sizeof server) != 0) net::fail("connect");

    // With the space, "17 " doesn't match an answer to question 170.
    const std::string prefix = std::to_string(id) + " ";
    const std::string packet = prefix + std::string(question);

    for (int attempt = 0; attempt < attempts; ++attempt) {
        // The result is ignored on purpose: a packet we couldn't send is a lost packet.
        (void)::send(socket.fd(), packet.data(), packet.size(), 0);

        // A fixed point in time. Each poll gets only what is left until then, so noise
        // cannot keep us here.
        const auto deadline = Clock::now() + timeout;
        while (true) {
            // ceil: with 0.4 ms left, rounding down would turn the loop without waiting.
            auto left = std::chrono::ceil<std::chrono::milliseconds>(deadline - Clock::now());
            if (left.count() <= 0) break;
            pollfd p{socket.fd(), POLLIN, 0};
            if (::poll(&p, 1, static_cast<int>(left.count())) <= 0) continue;

            char buffer[65536];  // no UDP packet is larger
            ssize_t n = ::recv(socket.fd(), buffer, sizeof buffer, 0);
            if (n < 0) {
                // "Connection refused": the server's computer told us that nobody
                // listens. It may be restarting, so use up the time and try again.
                std::this_thread::sleep_until(deadline);
                break;
            }
            std::string_view answer(buffer, static_cast<std::size_t>(n));
            if (answer.starts_with(prefix)) return std::string(answer.substr(prefix.size()));
        }
    }
    return std::nullopt;
}

// Two things a real client adds. The waiting time doubles after each attempt, with a
// little randomness, so a server in trouble isn't flooded. And the id is random: if
// an attacker can guess it, they can send a false answer first (this has happened to
// DNS). Note also that the server may see the same question twice. That must be
// harmless: the question has to be "idempotent".
