// load_balancer: Capstone: a load balancer
//
// One server is never enough: it breaks, it needs updates, it gets too slow. So
// clients connect to a load balancer, and it passes them on to one of many
// equal servers, the BACKENDS. HAProxy, NGINX and Envoy do this for most of the
// internet. Yours works on the level of TCP: it copies bytes in both directions
// and doesn't care what they mean.
//
//     client ----\                      /---- backend 0
//     client ------ [Proxy | Pool] ----------- backend 1   (broken: skipped)
//     client ----/                      \---- backend 2
//
// The code has two halves. Pool decides which backend is next; it knows no sockets
// and no real clock, so it's easy to test. Proxy moves the bytes.
//
// YOUR TASK, in stages:
//
//   1. pick with Policy::round_robin, weighted: a backend with weight 3 gets three
//      times as many as one with weight 1, but not three in a row. "Smooth"
//      weighted round robin, from NGINX: for each pick, add to the score of every
//      candidate its weight. The highest score wins (the first one, if equal).
//      Take the sum of the candidates' weights away from the winner's score.
//   2. Policy::least_connections: the lowest active / weight wins (the first one,
//      if equal). And max_active: a full backend is no candidate.
//   3. Broken backends: after max_failures failed connections in a row, a
//      backend is EJECTED: no candidate for `ejection` ms. Then one single
//      connection may try. If it works, all is well again. If it fails, the
//      backend is ejected at once, for twice as long as the last time.
//   4. Health checks and draining. report_probe says whether a test worked: after
//      2 bad ones in a row a backend is down, after 3 good ones in a row up again.
//      drain takes a backend out of use for an update: no new connections, the old
//      ones go on.
//   5. Proxy::run: accept, pick, connect, copy in both directions, all in one
//      thread with poll(). net.hpp has the socket parts.
//   6. If connecting fails, tell the pool and try another backend, each at most
//      once per client. If none is left, close the client's connection.
//   7. Half-closed connections: if one side sends no more, pass that on
//      (shutdown_write) after its last bytes, but keep the other direction open.
//      And BACKPRESSURE: buffer at most about max_buffer bytes per direction. If the
//      receiver is slow, stop reading from the sender.
//   8. stop(): accept nobody new, serve the open connections to their end, return.
//
// Check it:  ./cppling check load_balancer
// Stuck?     ./cppling hint load_balancer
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
        // TODO: every backend needs some state next to its settings
    }

    // Chooses a backend for a new connection and counts it as active. Nothing
    // if there is no candidate. Those in `except` are none.
    std::optional<std::size_t> pick(Millis now, const std::set<std::size_t>& except = {}) {
        // TODO
        return std::nullopt;
    }

    // What became of a pick: connecting worked, or it failed (then the
    // connection is no longer active).
    void connected(std::size_t i) {
        // TODO
    }
    void failed(std::size_t i, Millis now) {
        // TODO
    }

    // A connection that had worked is over.
    void closed(std::size_t i) {
        // TODO
    }

    void report_probe(std::size_t i, bool ok) {
        // TODO
    }

    void drain(std::size_t i) {
        // TODO
    }

    int active(std::size_t i) const {
        // TODO
        return 0;
    }

    const Backend& backend(std::size_t i) const {
        // TODO
        static const Backend none;
        return none;
    }

private:
    PoolOptions options_;
};

class Proxy {
public:
    static constexpr std::size_t max_buffer = 64 * 1024;

    Proxy(Pool& pool, std::function<Millis()> clock) : pool_(pool), clock_(std::move(clock)), listener_(net::listen_local()) {}

    std::uint16_t port() const { return net::local_port(listener_); }

    // Only one thread calls this. While it runs, nobody else uses the pool.
    void run() {
        // TODO: one connection has two sockets and two directions. A small
        // struct for a direction (its buffer, "no more to come") saves a lot of code.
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
};
