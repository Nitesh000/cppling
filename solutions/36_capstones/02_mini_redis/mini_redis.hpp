// mini_redis: solution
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

// Reads "<type><number>\r\n" at `pos` and moves behind it. nullopt: incomplete.
inline std::optional<std::int64_t> read_header(std::string_view buffer, std::size_t& pos, char type, std::int64_t max) {
    if (pos >= buffer.size()) return std::nullopt;
    if (buffer[pos] != type) throw ProtocolError("unexpected type");
    const auto end = buffer.find("\r\n", pos);
    if (end == std::string_view::npos) {
        // Without this limit, somebody could fill our memory with one endless line.
        if (buffer.size() - pos > 32) throw ProtocolError("endless number");
        return std::nullopt;
    }
    const auto n = to_number(buffer.substr(pos + 1, end - pos - 1));
    if (!n || *n < 0 || *n > max) throw ProtocolError("bad length");
    pos = end + 2;
    return n;
}

inline std::optional<Request> parse_request(std::string& buffer) {
    std::size_t pos = 0;
    const auto count = read_header(buffer, pos, '*', max_arguments);
    if (!count) return std::nullopt;
    if (*count == 0) throw ProtocolError("empty request");
    Request request;
    for (std::int64_t i = 0; i < *count; ++i) {
        const auto length = read_header(buffer, pos, '$', max_length);
        if (!length) return std::nullopt;
        const auto size = static_cast<std::size_t>(*length);
        if (buffer.size() < pos + size + 2) {
            if (buffer.size() > pos + size && buffer[pos + size] != '\r') throw ProtocolError("missing line break");
            return std::nullopt;
        }
        if (buffer.compare(pos + size, 2, "\r\n") != 0) throw ProtocolError("missing line break");
        request.push_back(buffer.substr(pos, size));
        pos += size + 2;
    }
    buffer.erase(0, pos);
    return request;
    // An incomplete request is parsed from its start again whenever more data
    // comes. That's simple, and cheap for small requests. Redis remembers how
    // far it got, which matters for values of several megabytes.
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
        const auto& table = commands();
        const auto it = table.find(upper(request.at(0)));
        if (it == table.end()) return reply::error("ERR unknown command '" + request[0] + "'");
        const Command& command = it->second;
        const auto arguments = request.size() - 1;
        if (arguments < command.min || arguments > command.max) {
            std::string name = request[0];
            for (char& c : name)
                if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            return reply::error("ERR wrong number of arguments for '" + name + "' command");
        }
        now_ = now;
        try {
            return (this->*command.run)(request);
        } catch (const CommandError& e) {
            // Exceptions fit here: every command can fail in the same few
            // ways, deep inside a helper, and always with the same result.
            return reply::error(e.what());
        }
    }

    // Deletes all expired keys.
    void sweep(Millis now) {
        // Redis has millions of keys and one thread, so it can't look at all of
        // them. It tests a few random ones, ten times a second.
        std::erase_if(entries_, [now](const auto& item) { return item.second.expires && *item.second.expires <= now; });
    }

    // How many keys take up memory, including expired ones that weren't freed yet.
    std::size_t size() const {
        return entries_.size();
    }

private:
    using List = std::deque<std::string>;  // fast at both ends
    struct Entry {
        std::variant<std::string, List> value;
        std::optional<Millis> expires;
    };
    struct CommandError : std::runtime_error {
        using std::runtime_error::runtime_error;
    };
    struct Command {
        std::size_t min, max;  // arguments without the name
        std::string (Database::*run)(const Request&);
    };

    std::unordered_map<std::string, Entry> entries_;
    Millis now_ = 0;

    static const std::unordered_map<std::string, Command>& commands() {
        constexpr std::size_t any = max_arguments;
        static const std::unordered_map<std::string, Command> table{
            {"PING", {0, 1, &Database::ping}},      {"ECHO", {1, 1, &Database::echo}},   {"SET", {2, any, &Database::set}},
            {"GET", {1, 1, &Database::get}},        {"DEL", {1, any, &Database::del}},   {"EXISTS", {1, any, &Database::exists}},
            {"INCR", {1, 1, &Database::incr}},      {"EXPIRE", {2, 2, &Database::expire}}, {"TTL", {1, 1, &Database::ttl}},
            {"LPUSH", {2, any, &Database::push}},   {"RPUSH", {2, any, &Database::push}}, {"LPOP", {1, 1, &Database::lpop}},
            {"LLEN", {1, 1, &Database::llen}},      {"LRANGE", {3, 3, &Database::lrange}},
        };
        return table;
    }

    // The only way to an entry. So no command can forget about expiry.
    Entry* lookup(const std::string& key) {
        const auto it = entries_.find(key);
        if (it == entries_.end()) return nullptr;
        if (it->second.expires && *it->second.expires <= now_) {
            entries_.erase(it);
            return nullptr;
        }
        return &it->second;
    }

    // nullptr: no such key. Throws if it has the wrong type.
    template <class T>
    T* lookup_as(const std::string& key) {
        Entry* entry = lookup(key);
        if (!entry) return nullptr;
        if (auto* value = std::get_if<T>(&entry->value)) return value;
        throw CommandError("WRONGTYPE Operation against a key holding the wrong kind of value");
    }

    static std::int64_t number(std::string_view text) {
        if (auto n = to_number(text)) return *n;
        throw CommandError("ERR value is not an integer or out of range");
    }

    std::string ping(const Request& r) { return r.size() == 1 ? reply::simple("PONG") : reply::bulk(r[1]); }
    std::string echo(const Request& r) { return reply::bulk(r[1]); }

    std::string set(const Request& r) {
        std::optional<Millis> expires;
        if (r.size() != 3) {
            if (r.size() != 5 || upper(r[3]) != "PX") throw CommandError("ERR syntax error");
            const auto ms = number(r[4]);
            if (ms <= 0 || ms > max_expiry) throw CommandError("ERR invalid expire time");
            expires = now_ + ms;
        }
        entries_[r[1]] = {r[2], expires};
        return reply::simple("OK");
    }
    std::string get(const Request& r) {
        const auto* value = lookup_as<std::string>(r[1]);
        return value ? reply::bulk(*value) : reply::nil();
    }
    std::string del(const Request& r) {
        std::int64_t count = 0;
        for (std::size_t i = 1; i < r.size(); ++i)
            if (lookup(r[i])) count += static_cast<std::int64_t>(entries_.erase(r[i]));
        return reply::number(count);
    }
    std::string exists(const Request& r) {
        return reply::number(std::count_if(r.begin() + 1, r.end(), [this](const std::string& key) { return lookup(key) != nullptr; }));
    }
    std::string incr(const Request& r) {
        auto* value = lookup_as<std::string>(r[1]);
        const auto n = value ? number(*value) : 0;
        if (n == INT64_MAX) throw CommandError("ERR value is not an integer or out of range");
        if (value)
            *value = std::to_string(n + 1);
        else
            entries_[r[1]] = {std::to_string(n + 1), std::nullopt};
        return reply::number(n + 1);
    }

    std::string expire(const Request& r) {
        const auto seconds = number(r[2]);
        if (seconds > max_expiry) throw CommandError("ERR invalid expire time");
        Entry* entry = lookup(r[1]);
        if (!entry) return reply::number(0);
        if (seconds <= 0)
            entries_.erase(r[1]);
        else
            entry->expires = now_ + seconds * 1000;
        return reply::number(1);
    }
    std::string ttl(const Request& r) {
        const Entry* entry = lookup(r[1]);
        if (!entry) return reply::number(-2);
        if (!entry->expires) return reply::number(-1);
        return reply::number((*entry->expires - now_ + 999) / 1000);
    }

    std::string push(const Request& r) {
        auto* list = lookup_as<List>(r[1]);
        if (!list) list = &std::get<List>((entries_[r[1]] = {List{}, std::nullopt}).value);
        const bool left = upper(r[0]) == "LPUSH";
        for (std::size_t i = 2; i < r.size(); ++i) left ? list->push_front(r[i]) : list->push_back(r[i]);
        return reply::number(static_cast<std::int64_t>(list->size()));
    }
    std::string lpop(const Request& r) {
        auto* list = lookup_as<List>(r[1]);
        if (!list) return reply::nil();
        const std::string first = std::move(list->front());  // never empty: see below
        list->pop_front();
        if (list->empty()) entries_.erase(r[1]);
        return reply::bulk(first);
    }
    std::string llen(const Request& r) {
        const auto* list = lookup_as<List>(r[1]);
        return reply::number(list ? static_cast<std::int64_t>(list->size()) : 0);
    }
    std::string lrange(const Request& r) {
        const auto* list = lookup_as<List>(r[1]);
        auto from = number(r[2]), to = number(r[3]);
        std::vector<std::string> out;
        if (list) {
            const auto size = static_cast<std::int64_t>(list->size());
            if (from < 0) from = std::max<std::int64_t>(from + size, 0);
            if (to < 0) to += size;
            to = std::min(to, size - 1);
            for (auto i = from; i <= to; ++i) out.push_back(reply::bulk((*list)[static_cast<std::size_t>(i)]));
        }
        return reply::array(out);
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
        const std::string name = upper(request.at(0));
        if (name == "MULTI") {
            if (queue_) return reply::error("ERR MULTI calls can not be nested");
            queue_.emplace();
            return reply::simple("OK");
        }
        if (name == "EXEC" || name == "DISCARD") {
            if (!queue_) return reply::error("ERR " + name + " without MULTI");
            const auto queue = std::exchange(queue_, std::nullopt);
            if (name == "DISCARD") return reply::simple("OK");
            // One thread runs everything, so nothing can come in between. A
            // command that fails doesn't stop the others: Redis has no rollback.
            std::vector<std::string> replies;
            for (const auto& r : *queue) replies.push_back(db_.run(r, now));
            return reply::array(replies);
        }
        if (queue_) {
            queue_->push_back(request);
            return reply::simple("QUEUED");
        }
        return db_.run(request, now);
    }

private:
    Database& db_;
    std::optional<std::vector<Request>> queue_;  // has a value between MULTI and EXEC
};

class Server {
public:
    explicit Server(std::function<Millis()> clock) : clock_(std::move(clock)), listener_(net::listen_local()) {}

    std::uint16_t port() const { return net::local_port(listener_); }

    // Serves clients until stop() is called. Only one thread calls this.
    void run() {
        while (!stopped_) {
            std::vector<pollfd> polls{{wakeup_.fd(), POLLIN, 0}, {listener_.get(), POLLIN, 0}};
            for (const auto& client : clients_) {
                // Ask for POLLOUT only if something is waiting. A socket is
                // nearly always writable, so the loop would spin at 100 % CPU.
                // And read nothing from a client that doesn't fetch its
                // answers, or they would pile up in our memory.
                const short events = client->output.empty() ? POLLIN : POLLOUT;
                polls.push_back({client->socket.get(), events, 0});
            }
            if (::poll(polls.data(), static_cast<nfds_t>(polls.size()), -1) < 0) {
                if (errno == EINTR) continue;
                net::fail("poll");
            }
            for (std::size_t i = 0; i < clients_.size(); ++i)
                if (polls[i + 2].revents) serve(*clients_[i]);
            std::erase_if(clients_, [](const auto& client) { return client->finished; });
            // New clients come last, so that the indexes above stay right.
            if (polls[1].revents)
                while (auto socket = net::accept_one(listener_)) clients_.push_back(std::make_unique<Client>(std::move(*socket), db_));
        }
        clients_.clear();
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

    struct Client {
        Client(net::Fd s, Database& db) : socket(std::move(s)), session(db) {}
        net::Fd socket;
        Session session;
        std::string input;   // arrived, but not a complete request yet
        std::string output;  // answers that the socket hasn't taken yet
        bool closing = false;   // close as soon as the output is sent
        bool finished = false;
    };
    std::vector<std::unique_ptr<Client>> clients_;

    void serve(Client& client) {
        if (client.output.empty()) {
            if (net::read_some(client.socket, client.input) == net::Io::closed) {
                client.finished = true;
                return;
            }
            try {
                while (auto request = parse_request(client.input)) client.output += client.session.run(*request, clock_());
            } catch (const ProtocolError&) {
                // After garbage nobody knows where the next request starts.
                client.output += reply::error("ERR Protocol error");
                client.closing = true;
            }
        }
        // Try to send at once. Mostly that works and saves a round of poll.
        const auto result = net::write_some(client.socket, client.output);
        client.finished = result == net::Io::closed || (client.closing && client.output.empty());
    }
};
