// chat_server: Checkpoint: a chat server
//
// Everything from this chapter in one program: an event loop with poll, lines cut out
// of a stream, outboxes, limits, and clients that behave badly.
//
//     ada                         server                         bob
//      |<------- name? -------------|                             |
//      |-------- ada -------------->|                             |
//      |<------- welcome ada -------|                             |
//      |<------- * bob joined ------|<------------ bob ---------- |
//      |-------- hi! -------------->|------------- <ada> hi! ---->|
//
// The rules, all lines end with "\n":
//
//  1. A new client gets "name?". Its first line is its name: 1 to 16 letters or digits
//     (ASCII). Otherwise "bad name", and if somebody has it already, "name taken". The
//     client may then try again.
//  2. A good name: the client gets "welcome NAME", all others with a name "* NAME joined".
//     Clients without a name get no chat messages.
//  3. A line of text goes to all others as "<NAME> text". Empty lines are ignored.
//  4. Lines that start with '/' are commands:
//         /who             "here: ada, bob" (sorted, with yourself), only for you
//         /msg NAME text   NAME gets "[ada] text". Nobody of that name: you get
//                          "no such user NAME". No text or no name: "bad command"
//         /quit            the server closes the connection
//         anything else    "bad command"
//  5. Whoever leaves, in whatever way: all others get "* NAME left". Clients that
//     never had a name leave silently. The name is free again.
//  6. "\r\n" ends a line as well (telnet sends that).
//  7. A client that sends more than max_line characters without an end of line is thrown
//     out. So is a client whose outbox grows above max_outbox: it doesn't read.
//
// YOUR TASK: write `run_once`, and what it needs. A good order:
//     a) accept, "name?", one outbox per client, sending
//     b) cut lines, a function that handles one line of one client
//     c) removing clients. Careful: a message to all may be the moment when you notice
//        that somebody else has to go. Mark clients first, erase them later, in one place.
// Nothing may block, except poll.
//
// When it's done, write a main function with `while (true) server.run_once(1000);` and
// talk to yourself in several terminals: nc 127.0.0.1 PORT
//
// Check it:  ./cppling check chat_server
// Stuck?     ./cppling hint chat_server
#pragma once

#include <poll.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "net.hpp"  // the helpers you know: Socket, listen_tcp, set_nonblocking, ...

class ChatServer {
public:
    static constexpr std::size_t max_line = 512;
    static constexpr std::size_t max_outbox = 256 * 1024;

    ChatServer() : listener_(net::listen_tcp()) { net::set_nonblocking(listener_.fd()); }

    std::uint16_t port() const { return net::local_port(listener_.fd()); }
    std::size_t clients() const { return clients_.size(); }

    // Waits up to timeout_ms, then handles everything that is ready.
    void run_once(int timeout_ms) {
        // TODO
        (void)timeout_ms;
    }

private:
    struct Client {
        net::Socket socket;
        std::string name;    // empty until it has one
        std::string inbox;   // the beginning of a line
        std::string outbox;  // not sent yet
        bool gone = false;   // to be removed at the end of run_once
    };

    net::Socket listener_;
    std::vector<std::unique_ptr<Client>> clients_;
};
