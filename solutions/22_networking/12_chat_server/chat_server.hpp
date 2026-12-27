// chat_server: solution
#pragma once

#include <poll.h>

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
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
        std::vector<pollfd> list{{listener_.fd(), POLLIN, 0}};
        for (const auto& c : clients_)
            list.push_back({c->socket.fd(), static_cast<short>(c->outbox.empty() ? POLLIN : POLLIN | POLLOUT), 0});
        int ready = ::poll(list.data(), static_cast<nfds_t>(list.size()), timeout_ms);
        if (ready < 0 && errno != EINTR) net::fail("poll");
        if (ready <= 0) return;

        for (std::size_t i = 0; i < clients_.size(); ++i)
            if (list[i + 1].revents & (POLLIN | POLLHUP | POLLERR)) receive(*clients_[i]);
        if (list[0].revents & POLLIN) accept_all();
        // After all the talking: send what is there, and say goodbye. A goodbye puts new
        // text into outboxes, so remove first and send second.
        remove_gone();
        for (auto& c : clients_) flush(*c);
        remove_gone();
    }

private:
    struct Client {
        net::Socket socket;
        std::string name;    // empty until it has one
        std::string inbox;   // the beginning of a line
        std::string outbox;  // not sent yet
        bool gone = false;   // to be removed at the end of run_once
    };

    static bool would_block() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR; }

    // --- The network: bytes in, bytes out ---

    void accept_all() {
        while (true) {
            net::Socket s(::accept(listener_.fd(), nullptr, nullptr));
            if (!s) return;
            net::set_nonblocking(s.fd());
            clients_.push_back(std::make_unique<Client>());
            clients_.back()->socket = std::move(s);
            tell(*clients_.back(), "name?");
        }
    }

    void receive(Client& c) {
        char buffer[4096];
        ssize_t n = ::recv(c.socket.fd(), buffer, sizeof buffer, 0);
        if (n < 0 && would_block()) return;
        if (n <= 0) {
            c.gone = true;
            return;
        }
        c.inbox.append(buffer, static_cast<std::size_t>(n));
        std::size_t start = 0;
        // `!c.gone`: after /quit, the rest of the inbox is worth nothing.
        for (std::size_t end; !c.gone && (end = c.inbox.find('\n', start)) != std::string::npos; start = end + 1) {
            std::string_view line(c.inbox.data() + start, end - start);
            if (line.ends_with('\r')) line.remove_suffix(1);
            if (line.size() > max_line) c.gone = true;
            else handle(c, line);
        }
        c.inbox.erase(0, start);
        if (c.inbox.size() > max_line + 1) c.gone = true;  // + 1 for a '\r'
    }

    static void flush(Client& c) {
        if (c.outbox.empty()) return;
        ssize_t n = ::send(c.socket.fd(), c.outbox.data(), c.outbox.size(), 0);
        if (n > 0) c.outbox.erase(0, static_cast<std::size_t>(n));
        if (n < 0 && !would_block()) c.gone = true;
    }

    // The only place where clients disappear. The goodbye to the others may push one of
    // them over the limit, so we repeat until nobody is left to remove.
    void remove_gone() {
        while (true) {
            auto it = std::ranges::find_if(clients_, [](const auto& c) { return c->gone; });
            if (it == clients_.end()) return;
            auto client = std::move(*it);
            clients_.erase(it);
            if (!client->name.empty()) tell_others(*client, "* " + client->name + " left");
        }
    }

    // --- The chat: lines in, lines out. No system calls below this point. ---

    static void tell(Client& c, std::string_view line) {
        if (c.gone) return;
        c.outbox += line;
        c.outbox += '\n';
        if (c.outbox.size() > max_outbox) c.gone = true;
    }

    void tell_others(const Client& from, std::string_view line) {
        for (auto& c : clients_)
            if (c.get() != &from && !c->name.empty()) tell(*c, line);
    }

    Client* find(std::string_view name) {
        for (auto& c : clients_)
            if (!c->gone && c->name == name) return c.get();
        return nullptr;
    }

    void handle(Client& c, std::string_view line) {
        if (c.name.empty()) return choose_name(c, line);
        if (line.empty()) return;
        if (line[0] != '/') return tell_others(c, "<" + c.name + "> " + std::string(line));

        if (line == "/quit") {
            c.gone = true;
        } else if (line == "/who") {
            std::vector<std::string> names;
            for (auto& other : clients_)
                if (!other->gone && !other->name.empty()) names.push_back(other->name);
            std::ranges::sort(names);
            std::string text;
            for (auto& n : names) text += (text.empty() ? "here: " : ", ") + n;
            tell(c, text);
        } else if (line.starts_with("/msg ")) {
            line.remove_prefix(5);
            auto space = line.find(' ');
            if (space == 0 || space == std::string_view::npos || space + 1 == line.size()) return tell(c, "bad command");
            std::string to(line.substr(0, space));
            if (Client* other = find(to)) tell(*other, "[" + c.name + "] " + std::string(line.substr(space + 1)));
            else tell(c, "no such user " + to);
        } else {
            tell(c, "bad command");
        }
    }

    void choose_name(Client& c, std::string_view name) {
        // Not std::isalnum: it depends on the locale and dislikes negative chars.
        auto allowed = [](char ch) { return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9'); };
        if (name.empty() || name.size() > 16 || !std::ranges::all_of(name, allowed)) return tell(c, "bad name");
        if (find(name)) return tell(c, "name taken");
        c.name = name;
        tell(c, "welcome " + c.name);
        tell_others(c, "* " + c.name + " joined");
    }

    net::Socket listener_;
    std::vector<std::unique_ptr<Client>> clients_;
};

// Why unique_ptr<Client>? The address of a client then stays the same when the vector
// grows, so `Client&` is safe while we work.
//
// The next steps on the way to a real chat: a time limit for clients without a name, a
// limit for messages per second, encryption (TLS), and epoll or kqueue for many
// thousand clients. If one thread isn't enough, run several loops, each with its own
// clients.
