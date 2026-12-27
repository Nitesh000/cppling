// mini_redis: Capstone: a Redis of your own
//
// Redis is a server that keeps data structures in memory. Nearly every large
// website uses it for caching, counters and queues. It handles 100 000 requests
// per second in ONE thread, with an event loop: ask the system which sockets have
// something to do, serve those, repeat. No locks, no races.
//
// Clients talk to it in a simple language, RESP. A request is an array of texts,
// each with its length in front, so they may contain anything:
//
//     *2\r\n$3\r\nGET\r\n$4\r\nname\r\n           GET name
//
//     +OK\r\n              simple text             -ERR what\r\n   an error
//     :42\r\n              a number                $3\r\nada\r\n   a text
//     $-1\r\n              nothing ("nil")         *2\r\n...       an array of replies
//
// TCP is a stream: a request may arrive in pieces, or ten at once. If you
// build this well, the real `redis-cli` can talk to your server.
//
// YOUR TASK, in stages. The boring socket parts are in net.hpp.
//
//   1. parse_request: take one complete request from the front of `buffer` and
//      remove it. nullopt if it isn't complete yet (then change nothing).
//      Throw ProtocolError for anything malformed: wrong first character, a length
//      that isn't a number, more than max_arguments or max_length, no \r\n where
//      it belongs. Notice it as early as possible, don't wait for more data.
//   2. Database::run for PING [text], ECHO, SET, GET, DEL k..., EXISTS k... and
//      INCR. Command names work in any case. The replies are described there.
//   3. Expiry: SET k v PX ms, EXPIRE k seconds, TTL k. `now` is a parameter.
//      An expired key is gone for every command. sweep(now) also frees
//      keys that nobody asks for. A plain SET removes the expiry; INCR keeps it.
//   4. Lists: LPUSH, RPUSH, LPOP, LLEN, LRANGE. Negative indexes count
//      from the end. A list that becomes empty is deleted. Commands for the wrong type
//      give the WRONGTYPE error and change nothing.
//   5. Session: MULTI, EXEC and DISCARD. After MULTI, commands are only
//      queued, and EXEC runs them all, with nobody in between.
//   6. Server::run: the event loop with poll(). Many clients, requests in pieces,
//      many requests at once ("pipelining"), answers larger than what the
//      socket takes at once, clients that vanish. After a ProtocolError send
//      "-ERR Protocol error\r\n" and close that connection. stop() may be called from
//      another thread and ends run().
//
// Check it:  ./cppling check mini_redis
// Stuck?     ./cppling hint mini_redis
#pragma once

#include <algorithm>
#include <atomic>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include "net.hpp"

using Request = std::vector<std::string>;  // {"SET", "name", "ada"}
using Millis = std::int64_t;

struct ProtocolError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

inline constexpr std::int64_t max_arguments = 1024;
inline constexpr std::int64_t max_length = 1024 * 1024;
inline constexpr std::int64_t max_expiry = 1'000'000'000'000;  // for EXPIRE and PX, so that nothing overflows

// Helpers that write replies. All commands return such a text.
namespace reply {
inline std::string simple(std::string_view text) { return "+" + std::string(text) + "\r\n"; }
inline std::string error(std::string_view text) { return "-" + std::string(text) + "\r\n"; }
inline std::string number(std::int64_t n) { return ":" + std::to_string(n) + "\r\n"; }
inline std::string bulk(std::string_view text) { return "$" + std::to_string(text.size()) + "\r\n" + std::string(text) + "\r\n"; }
inline std::string nil() { return "$-1\r\n"; }
// The items are finished replies.
inline std::string array(const std::vector<std::string>& items) {
    std::string out = "*" + std::to_string(items.size()) + "\r\n";
    for (const auto& item : items) out += item;
    return out;
}
}  // namespace reply

// A whole text as a number, or nothing: "12" and "-3", but not "1x", " 1" or "".
inline std::optional<std::int64_t> to_number(std::string_view text) {
    std::int64_t n = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), n);
    if (error != std::errc{} || end != text.data() + text.size()) return std::nullopt;
    return n;
}

inline std::string upper(std::string text) {
    for (char& c : text)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return text;
}

inline std::optional<Request> parse_request(std::string& buffer) {
    // TODO
    return std::nullopt;
}

class Database {
public:
    // The errors, word for word:
    //   ERR unknown command 'foo'                       (as the client wrote it)
    //   ERR wrong number of arguments for 'get' command (in lower case)
    //   ERR value is not an integer or out of range     (also if INCR would overflow)
    //   ERR syntax error                                (SET with unknown options)
    //   ERR invalid expire time                         (PX with a number <= 0, or EXPIRE
    //                                                    or PX with more than max_expiry)
    //   WRONGTYPE Operation against a key holding the wrong kind of value
    //
    // The replies:
    //   PING          +PONG, or the given text as bulk
    //   ECHO t        t as bulk
    //   SET k v       +OK
    //   GET k         the value as bulk, or nil
    //   DEL k...      how many existed        EXISTS k...  how many exist
    //   INCR k        the new number; a missing key counts as 0
    //   EXPIRE k s    1, or 0 if there's no such key. s <= 0 deletes it at once
    //   TTL k         -2: no such key, -1: no expiry, else the seconds, rounded up
    //   LPUSH k v...  the new length (LPUSH k a b gives b, a)      RPUSH the same
    //   LPOP k        the first item as bulk, or nil               LLEN k
    //   LRANGE k a b  an array of the items a to b, both included, cut to what exists
    std::string run(const Request& request, Millis now) {
        // TODO: a table from command name to function and number of arguments
        // is easier to extend than a long chain of ifs.
        return reply::error("ERR unknown command '" + request.at(0) + "'");
    }

    // Deletes all expired keys.
    void sweep(Millis now) {
        // TODO
    }

    // How many keys take up memory, including expired ones that weren't freed yet.
    std::size_t size() const {
        // TODO
        return 0;
    }
};

// What the server knows about one client.
class Session {
public:
    explicit Session(Database& db) : db_(db) {}

    // MULTI -> +OK, then every command -> +QUEUED. EXEC -> array of all replies.
    // DISCARD -> +OK and forgets the queue. All three are case-insensitive.
    // Errors: ERR MULTI calls can not be nested (the queue goes on after it),
    //         ERR EXEC without MULTI, ERR DISCARD without MULTI
    std::string run(const Request& request, Millis now) {
        // TODO
        return db_.run(request, now);
    }

private:
    Database& db_;
};

class Server {
public:
    explicit Server(std::function<Millis()> clock) : clock_(std::move(clock)), listener_(net::listen_local()) {}

    std::uint16_t port() const { return net::local_port(listener_); }

    // Serves clients until stop() is called. Only one thread calls this.
    void run() {
        // TODO. Each round: build a vector of pollfd (the wakeup, the listener,
        // every client), call ::poll without a time limit, then look at `revents`.
    }

    // May be called from any thread.
    void stop() {
        stopped_ = true;
        wakeup_.notify();
    }

private:
    std::function<Millis()> clock_;
    net::Fd listener_;
    net::Wakeup wakeup_;
    std::atomic<bool> stopped_ = false;
    Database db_;
};
