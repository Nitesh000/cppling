// load_balancer: solution
#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "net.hpp"

using Millis = std::int64_t;

enum class Policy { round_robin, least_connections };

struct Backend {
    std::uint16_t port = 0;
    int weight = 1;
    int max_active = 1'000'000;
};

struct PoolOptions {
    Policy policy = Policy::round_robin;
    int max_failures = 3;
    Millis ejection = 1000;
};

class Pool {
public:
    Pool(std::vector<Backend> backends, PoolOptions options) : options_(options) {
        for (const auto& b : backends) {
            members_.emplace_back();
            members_.back().backend = b;
            members_.back().next_ejection = options.ejection;
        }
    }

    // Chooses a backend for a new connection and counts it as active. Nothing
    // if there is no candidate. Those in `except` are none.
    std::optional<std::size_t> pick(Millis now, const std::set<std::size_t>& except = {}) {
        std::vector<std::size_t> candidates;
        for (std::size_t i = 0; i < members_.size(); ++i)
            if (!except.contains(i) && available(members_[i], now)) candidates.push_back(i);
        if (candidates.empty()) return std::nullopt;

        const std::size_t winner = options_.policy == Policy::round_robin ? smooth_round_robin(candidates) : least_connections(candidates);
        auto& m = members_[winner];
        ++m.active;
        if (m.ejected_until) m.trial = true;
        return winner;
    }

    // What became of a pick: connecting worked, or it failed (then the
    // connection is no longer active).
    void connected(std::size_t i) {
        auto& m = members_[i];
        m.failures = 0;
        m.ejected_until.reset();
        m.trial = false;
        m.next_ejection = options_.ejection;
    }
    void failed(std::size_t i, Millis now) {
        auto& m = members_[i];
        --m.active;
        ++m.failures;
        // Connections that were started before the ejection may still fail
        // during it. They say nothing new, so they don't make it longer.
        const bool already_out = m.ejected_until && !m.trial;
        if (already_out || (!m.trial && m.failures < options_.max_failures)) return;
        m.ejected_until = now + m.next_ejection;
        m.next_ejection *= 2;  // production code adds an upper limit and some randomness
        m.trial = false;
    }

    // A connection that had worked is over.
    void closed(std::size_t i) {
        --members_[i].active;
    }

    void report_probe(std::size_t i, bool ok) {
        auto& m = members_[i];
        // Two limits, so that a backend at the edge doesn't flicker.
        m.probes = ok ? std::max(m.probes, 0) + 1 : std::min(m.probes, 0) - 1;
        if (m.probes >= 3) m.down = false;
        if (m.probes <= -2) m.down = true;
    }

    void drain(std::size_t i) {
        members_[i].draining = true;
    }

    int active(std::size_t i) const {
        return members_[i].active;
    }

    const Backend& backend(std::size_t i) const {
        return members_[i].backend;
    }

private:
    PoolOptions options_;

    struct Member {
        Backend backend;
        int active = 0;
        std::int64_t score = 0;               // for smooth round robin
        int failures = 0;                     // in a row
        std::optional<Millis> ejected_until;  // stays set until a trial works
        bool trial = false;                   // a trial connection is on its way
        Millis next_ejection = 0;
        int probes = 0;                       // how many in a row, negative: bad ones
        bool down = false;
        bool draining = false;
    };
    std::vector<Member> members_;

    static bool available(const Member& m, Millis now) {
        if (m.down || m.draining || m.active >= m.backend.max_active) return false;
        return !m.ejected_until || (now >= *m.ejected_until && !m.trial);
    }

    std::size_t smooth_round_robin(const std::vector<std::size_t>& candidates) {
        std::int64_t total = 0;
        std::size_t winner = candidates.front();
        for (std::size_t i : candidates) {
            members_[i].score += members_[i].backend.weight;
            total += members_[i].backend.weight;
            if (members_[i].score > members_[winner].score) winner = i;
        }
        members_[winner].score -= total;
        return winner;
    }

    std::size_t least_connections(const std::vector<std::size_t>& candidates) const {
        // a/b < c/d without division: a*d < c*b
        return *std::ranges::min_element(candidates, [this](std::size_t x, std::size_t y) {
            const auto &a = members_[x], &b = members_[y];
            return std::int64_t{a.active} * b.backend.weight < std::int64_t{b.active} * a.backend.weight;
        });
        // With several load balancers, "least" sends all of them to the same
        // backend at once. The cure: pick two at random, take the better one.
    }
};

class Proxy {
public:
    static constexpr std::size_t max_buffer = 64 * 1024;

    Proxy(Pool& pool, std::function<Millis()> clock) : pool_(pool), clock_(std::move(clock)), listener_(net::listen_local()) {}

    std::uint16_t port() const { return net::local_port(listener_); }

    // Only one thread calls this. While it runs, nobody else uses the pool.
    void run() {
        while (true) {
            // Look only once per round. If stop() came between two looks, this
            // round could watch neither the wakeup nor new clients, and sleep for ever.
            const bool stopping = stopping_;
            if (stopping && tunnels_.empty()) break;
            // A pollfd with fd -1 is ignored. That keeps the positions simple:
            // tunnel i has its client at 2 + 2i and its server right after it.
            std::vector<pollfd> polls{{wakeup_.fd(), POLLIN, 0}, {stopping ? -1 : listener_.get(), POLLIN, 0}};
            if (stopping) polls[0].fd = -1;  // it was read by nobody and would wake us for ever
            for (const auto& t : tunnels_) {
                polls.push_back(wanted(t->client, t->connecting ? 0 : events(t->up, t->down)));
                polls.push_back(wanted(t->server, t->connecting ? POLLOUT : events(t->down, t->up)));
            }
            if (::poll(polls.data(), static_cast<nfds_t>(polls.size()), -1) < 0) {
                if (errno == EINTR) continue;
                net::fail("poll");
            }
            for (std::size_t i = 0; i < tunnels_.size(); ++i)
                if (polls[2 + 2 * i].revents || polls[3 + 2 * i].revents) serve(*tunnels_[i]);
            std::erase_if(tunnels_, [](const auto& t) { return t->finished; });
            if (polls[1].revents)
                while (auto client = net::accept_one(listener_)) {
                    tunnels_.push_back(std::make_unique<Tunnel>());
                    tunnels_.back()->client = std::move(*client);
                    connect_next(*tunnels_.back());
                }
            std::erase_if(tunnels_, [](const auto& t) { return t->finished; });
        }
        // The listener stays open until the proxy is destroyed. In a real
        // update, the new process takes over the listening socket first.
    }

    // May be called from any thread.
    void stop() {
        stopping_ = true;
        wakeup_.notify();
    }

private:
    Pool& pool_;
    std::function<Millis()> clock_;
    net::Fd listener_;
    net::Wakeup wakeup_;
    std::atomic<bool> stopping_ = false;

    // One direction: read from here, write to there.
    struct Pipe {
        std::string buffer;
        bool ended = false;   // the sender has sent its last byte
        bool passed = false;  // and the receiver has been told
    };
    struct Tunnel {
        net::Fd client, server;
        std::size_t backend = 0;
        std::set<std::size_t> tried;
        bool connecting = false;
        bool finished = false;
        Pipe up;    // client -> server
        Pipe down;  // server -> client
    };
    std::vector<std::unique_ptr<Tunnel>> tunnels_;

    // What a socket has to wait for, if `in` comes from it and `out` goes to it.
    static short events(const Pipe& in, const Pipe& out) {
        short e = 0;
        // Not reading is all it takes for backpressure. The buffers of the
        // system fill up, and TCP itself tells the sender to slow down.
        if (!in.ended && in.buffer.size() < max_buffer) e |= POLLIN;
        if (!out.buffer.empty()) e |= POLLOUT;
        return e;
    }
    static pollfd wanted(const net::Fd& fd, short events) {
        // Without events, poll would still report hang-ups, again and again.
        return {events ? fd.get() : -1, events, 0};
    }

    void connect_next(Tunnel& t) {
        const auto choice = pool_.pick(clock_(), t.tried);
        if (!choice) {
            t.finished = true;  // closes the client
            return;
        }
        t.backend = *choice;
        t.tried.insert(*choice);
        t.server = net::start_connect(pool_.backend(*choice).port);
        t.connecting = true;
    }

    void serve(Tunnel& t) {
        if (t.connecting) {
            // Nothing has been read from the client yet, so nothing is lost
            // when we go on to another backend. Later this isn't possible: half
            // of a request may already have had its effect.
            if (!net::connect_worked(t.server)) {
                pool_.failed(t.backend, clock_());
                connect_next(t);
                return;
            }
            t.connecting = false;
            pool_.connected(t.backend);
        }
        const bool alive = transfer(t.client, t.server, t.up) && transfer(t.server, t.client, t.down);
        if (!alive || (t.up.passed && t.down.passed)) {
            pool_.closed(t.backend);
            t.finished = true;
        }
    }

    // Moves what can be moved now. The sockets never block, so it's fine to try
    // without knowing which one poll meant. False if the connection is broken.
    static bool transfer(const net::Fd& from, const net::Fd& to, Pipe& pipe) {
        if (!pipe.ended && pipe.buffer.size() < max_buffer) {
            const auto result = net::read_some(from, pipe.buffer);
            if (result == net::Io::error) return false;
            if (result == net::Io::eof) pipe.ended = true;
        }
        if (net::write_some(to, pipe.buffer) == net::Io::error) return false;
        if (pipe.ended && pipe.buffer.empty() && !pipe.passed) {
            net::shutdown_write(to);
            pipe.passed = true;
        }
        return true;
    }
};
