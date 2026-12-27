// udp_ask: Questions on postcards
//
// UDP sends single packets, *datagrams*. It is fast, because there is no connection
// to set up. DNS, video calls and online games use it. The price: a packet may get
// lost, arrive twice, or arrive very late, and nobody tells you. Your program has to
// deal with that:
//
//     ask                         server
//      |--- "17 time?" ----X        |      lost: wait a moment, then send it again
//      |--- "17 time?" ------------>|
//      |<-- "16 12:00" -------------|      a late answer to an older question: ignore it
//      |<-- "17 12:01" -------------|      this one is ours
//
// The number at the front is how we recognise our answer.
//
// `poll` with one socket is the simplest way to wait with a limit. For UDP, `connect`
// sends nothing. It only remembers the address, so that `send` works, and packets
// from anybody else are ignored.
//
// YOUR TASK: write `ask`. Rules:
//
// * Send "<id> <question>" to 127.0.0.1:port, then wait up to `timeout` for a packet
//   that starts with "<id> ". Return the text after it.
// * Wrong packets are ignored. They must not make the waiting longer.
// * No answer in time: send again. Send `attempts` packets at most, then return
//   std::nullopt.
// * If nobody listens on the port, recv or send may fail with ECONNREFUSED. The server
//   may just be restarting, so treat that like a lost packet: wait, then try again.
//
// Check it:  ./cppling check udp_ask
// Stuck?     ./cppling hint udp_ask
#pragma once

#include <poll.h>

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "net.hpp"  // net::udp_socket, net::loopback

inline std::optional<std::string> ask(std::uint16_t port, std::uint32_t id, std::string_view question, int attempts,
                                      std::chrono::milliseconds timeout) {
    // TODO
    (void)port;
    (void)id;
    (void)question;
    (void)attempts;
    (void)timeout;
    return std::nullopt;
}
