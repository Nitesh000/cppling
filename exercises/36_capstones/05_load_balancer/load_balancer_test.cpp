#include "load_balancer.hpp"

#include <sys/time.h>

#include <atomic>
#include <future>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "stages.hpp"

namespace {

std::vector<Backend> weights(const std::vector<int>& w) {
    std::vector<Backend> out;
    for (int weight : w) out.push_back({.port = 0, .weight = weight});
    return out;
}

// Picks n times: "0120". A dash means that there was no candidate.
std::string picks(Pool& pool, int n, Millis now = 0, const std::set<std::size_t>& except = {}) {
    std::string out;
    for (int i = 0; i < n; ++i) {
        const auto choice = pool.pick(now, except);
        out += choice ? static_cast<char>('0' + *choice) : '-';
    }
    return out;
}

// A blocking connection that gives up after 5 seconds of silence.
struct Client {
    net::Fd socket;
    explicit Client(net::Fd fd) : socket(std::move(fd)) {
        const timeval limit{5, 0};
        ::setsockopt(socket.get(), SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
    }
    explicit Client(std::uint16_t port) : Client(net::Fd(::socket(AF_INET, SOCK_STREAM, 0))) {
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port = htons(port);
        REQUIRE(::connect(socket.get(), reinterpret_cast<sockaddr*>(&address), sizeof address) == 0);
    }
    void send(std::string text) {
        while (!text.empty())
            if (net::write_some(socket, text) == net::Io::error) return;
    }
    void end() { net::shutdown_write(socket); }
    // Reads n bytes, or until the other side ends.
    std::string receive(std::size_t n = SIZE_MAX) {
        std::string out;
        while (out.size() < n) {
            char chunk[65536];
            const auto got = ::recv(socket.get(), chunk, std::min(sizeof chunk, n - out.size()), 0);
            if (got < 0) return out + "(silence or error)";
            if (got == 0) break;
            out.append(chunk, static_cast<std::size_t>(got));
        }
        return out;
    }
};

// A server that runs `serve` for each connection, in a thread of its own.
struct TestServer {
    net::Fd listener = net::listen_local();
    std::atomic<int> connections = 0;
    std::function<void(Client&)> serve;
    std::atomic<bool> stopping = false;
    std::vector<std::thread> threads;
    std::thread acceptor;

    explicit TestServer(std::function<void(Client&)> s) : serve(std::move(s)) {
        acceptor = std::thread([this] {
            while (!stopping) {
                pollfd p{listener.get(), POLLIN, 0};
                ::poll(&p, 1, 20);
                const int fd = ::accept(listener.get(), nullptr, nullptr);
                if (fd < 0) continue;
                ::fcntl(fd, F_SETFL, ::fcntl(fd, F_GETFL) & ~O_NONBLOCK);
                ++connections;
                threads.emplace_back([this, fd] {
                    Client c{net::Fd(fd)};
                    serve(c);
                });
            }
        });
    }
    ~TestServer() {
        stopping = true;
        acceptor.join();
        for (auto& t : threads) t.join();
    }
    std::uint16_t port() const { return net::local_port(listener); }
};

// Says its name, then sends everything back.
std::function<void(Client&)> echo(const std::string& name) {
    return [name](Client& c) {
        c.send(name + ":");
        while (true) {
            char chunk[4096];
            const auto n = ::recv(c.socket.get(), chunk, sizeof chunk, 0);
            if (n <= 0) return;
            c.send(std::string(chunk, static_cast<std::size_t>(n)));
        }
    };
}

struct Running {
    std::atomic<Millis> now = 0;
    Pool pool;
    Proxy proxy{pool, [this] { return now.load(); }};
    std::thread thread;
    Running(std::vector<Backend> backends, PoolOptions options) : pool(std::move(backends), options), thread([this] { proxy.run(); }) {}
    ~Running() { stop(); }
    void stop() {
        proxy.stop();
        if (thread.joinable()) thread.join();
    }
};

// Taken, but nobody listens: connecting is refused, and no other program can get the port.
std::uint16_t dead_port() {
    static std::vector<net::Fd> bound;
    bound.emplace_back(::socket(AF_INET, SOCK_STREAM, 0));
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    REQUIRE(::bind(bound.back().get(), reinterpret_cast<sockaddr*>(&address), sizeof address) == 0);
    return net::local_port(bound.back());
}

}  // namespace

STAGE(1, "round robin takes turns") {
    Pool pool(weights({1, 1, 1}), {});
    CHECK(picks(pool, 7) == "0120120");
    CHECK(pool.active(0) == 3);
    Pool none({}, {});
    CHECK(picks(none, 1) == "-");
}

STAGE(1, "weighted round robin is smooth") {
    Pool pool(weights({5, 1, 1}), {});
    CHECK_MESSAGE(picks(pool, 14) == "00102000010200", "5 of 7 go to backend 0, but the others come in between");
    Pool excluded(weights({1, 1, 1}), {});
    CHECK(picks(excluded, 4, 0, {1}) == "0202");
    CHECK(picks(excluded, 1, 0, {0, 1, 2}) == "-");
}

STAGE(2, "least connections") {
    Pool pool(weights({1, 1, 1}), {.policy = Policy::least_connections});
    CHECK(picks(pool, 3) == "012");
    pool.connected(1);
    pool.closed(1);
    CHECK(pool.active(1) == 0);
    CHECK_MESSAGE(picks(pool, 3) == "101", "first the empty one, then all are equal, then 1 and 2 have less than 0");
    Pool weighted(weights({1, 3}), {.policy = Policy::least_connections});
    CHECK_MESSAGE(picks(weighted, 8) == "01110111", "backend 1 can take three times as much");
}

STAGE(2, "full backends are left out") {
    for (Policy policy : {Policy::round_robin, Policy::least_connections}) {
        Pool pool({{.port = 0, .weight = 1, .max_active = 1}, {.port = 0, .weight = 1, .max_active = 2}}, {.policy = policy});
        CHECK(picks(pool, 4) == "011-");
        pool.connected(0);
        pool.closed(0);
        CHECK(picks(pool, 2) == "0-");
    }
}

STAGE(3, "a broken backend is ejected") {
    Pool pool(weights({1, 1}), {.policy = Policy::round_robin, .max_failures = 2, .ejection = 1000});
    CHECK(picks(pool, 2, 0) == "01");
    pool.failed(0, 0);
    CHECK_MESSAGE(pool.active(0) == 0, "a failed connection isn't active");
    pool.connected(1);
    CHECK(picks(pool, 2, 0) == "01");
    pool.connected(0);
    CHECK(picks(pool, 1, 0) == "0");
    pool.failed(0, 0);
    CHECK_MESSAGE(picks(pool, 2, 0) == "10", "two failures, but one in between worked, so they aren't in a row");
    pool.failed(0, 10);
    CHECK_MESSAGE(picks(pool, 4, 10) == "1111", "that was the second in a row");
    CHECK(picks(pool, 1, 1009, {1}) == "-");
    CHECK_MESSAGE(picks(pool, 2, 1010, {1}) == "0-", "after 1000 ms, one connection may try, and only one");
    pool.connected(0);
    CHECK_MESSAGE(picks(pool, 3, 1010, {1}) == "000", "the trial worked");
    pool.failed(0, 1020);
    CHECK_MESSAGE(picks(pool, 1, 1020, {1}) == "0", "counting starts from zero again");
}

STAGE(3, "each failed trial doubles the time") {
    Pool pool(weights({1}), {.policy = Policy::round_robin, .max_failures = 1, .ejection = 100});
    Millis now = 0;
    CHECK(picks(pool, 1, now) == "0");
    pool.failed(0, now);
    for (Millis wait : {100, 200, 400, 800}) {
        CAPTURE(wait);
        CHECK(picks(pool, 1, now + wait - 1) == "-");
        now += wait;
        CHECK(picks(pool, 1, now) == "0");
        pool.failed(0, now);
    }
    now += 1600;
    CHECK(picks(pool, 1, now) == "0");
    pool.connected(0);
    CHECK(picks(pool, 1, now) == "0");
    pool.failed(0, now);
    CHECK_MESSAGE(picks(pool, 1, now + 100) == "0", "after a success, the time begins at 100 again");
}

STAGE(3, "failures that come late don't make it longer") {
    Pool pool(weights({1}), {.policy = Policy::round_robin, .max_failures = 2, .ejection = 100});
    CHECK(picks(pool, 5, 0) == "00000");
    for (int i = 0; i < 5; ++i) pool.failed(0, i);
    CHECK(pool.active(0) == 0);
    CHECK(picks(pool, 1, 100) == "-");
    CHECK_MESSAGE(picks(pool, 1, 101) == "0", "it was ejected by the second failure, at 1. The others were already on their way");
    pool.failed(0, 101);
    CHECK(picks(pool, 1, 300) == "-");
    CHECK(picks(pool, 1, 301) == "0");
}

STAGE(4, "health checks") {
    Pool pool(weights({1, 1}), {});
    pool.report_probe(0, false);
    CHECK_MESSAGE(picks(pool, 2) == "01", "one bad probe isn't enough");
    pool.report_probe(0, true);
    pool.report_probe(0, false);
    CHECK(picks(pool, 2) == "01");
    pool.report_probe(0, false);
    CHECK_MESSAGE(picks(pool, 2) == "11", "two bad ones in a row");
    pool.report_probe(0, true);
    pool.report_probe(0, true);
    pool.report_probe(0, false);
    pool.report_probe(0, true);
    pool.report_probe(0, true);
    CHECK_MESSAGE(picks(pool, 1) == "1", "never three good ones in a row");
    pool.report_probe(0, true);
    CHECK(picks(pool, 1, 0, {1}) == "0");
}

STAGE(4, "draining") {
    Pool pool(weights({1, 1}), {});
    CHECK(picks(pool, 2) == "01");
    pool.connected(0);
    pool.drain(0);
    CHECK(picks(pool, 3) == "111");
    CHECK_MESSAGE(pool.active(0) == 1, "the open connection goes on");
    pool.closed(0);
    CHECK_MESSAGE(pool.active(0) == 0, "now backend 0 can be switched off");
}

STAGE(5, "bytes go through in both directions") {
    TestServer a(echo("a")), b(echo("b"));
    Running r({{.port = a.port()}, {.port = b.port()}}, {});
    for (const std::string name : {"a:", "b:", "a:", "b:"}) {
        Client c(r.proxy.port());
        CHECK_MESSAGE(c.receive(2) == name, "the server speaks first here, and the backends take turns");
        c.send("hello");
        CHECK(c.receive(5) == "hello");
        c.send("again");
        CHECK(c.receive(5) == "again");
    }
}

STAGE(5, "many clients at the same time") {
    TestServer a(echo("a"));
    Running r({{.port = a.port()}}, {});
    std::vector<Client> clients;
    for (int i = 0; i < 40; ++i) clients.emplace_back(r.proxy.port());
    for (auto& c : clients) CHECK(c.receive(2) == "a:");
    for (std::size_t i = 0; i < clients.size(); ++i) clients[i].send("client " + std::to_string(10 + i));
    for (std::size_t i = clients.size(); i-- > 0;) CHECK_MESSAGE(clients[i].receive(9) == "client " + std::to_string(10 + i), "every client should get its own bytes back");
}

STAGE(6, "clients don't notice a dead backend") {
    TestServer b(echo("b"));
    Running r({{.port = dead_port()}, {.port = b.port()}, {.port = dead_port()}}, {.policy = Policy::round_robin, .max_failures = 2, .ejection = 1000});
    for (int i = 0; i < 10; ++i) {
        CAPTURE(i);
        Client c(r.proxy.port());
        CHECK(c.receive(2) == "b:");
    }
    CHECK(b.connections == 10);
}

STAGE(6, "if nobody is left, the client is disconnected") {
    Running r({{.port = dead_port()}, {.port = dead_port()}}, {});
    Client c(r.proxy.port());
    CHECK_MESSAGE(c.receive() == "", "the connection should be closed, instead of staying silent");
}

STAGE(7, "one side can end while the other goes on") {
    TestServer counter([](Client& c) {
        const auto all = c.receive();  // until the client ends
        c.send("got " + std::to_string(all.size()) + " bytes");
    });
    Running r({{.port = counter.port()}}, {});
    Client c(r.proxy.port());
    c.send(std::string(3'000'000, 'x'));
    c.end();
    CHECK(c.receive() == "got 3000000 bytes");
}

STAGE(7, "a slow receiver slows the sender down") {
    std::promise<void> go;
    std::atomic<std::size_t> received = 0;
    TestServer slow([&, gate = go.get_future().share()](Client& c) {
        gate.wait();
        received = c.receive().size();
    });
    Running r({{.port = slow.port()}}, {});
    Client c(r.proxy.port());
    net::set_nonblocking(c.socket.get());
    constexpr std::size_t limit = 80'000'000;
    std::size_t sent = 0;
    std::string chunk;
    while (sent < limit) {
        pollfd p{c.socket.get(), POLLOUT, 0};
        if (::poll(&p, 1, 500) == 0) break;  // nobody takes any more
        chunk.resize(1'000'000);
        if (net::write_some(c.socket, chunk) == net::Io::error) break;
        sent += 1'000'000 - chunk.size();
    }
    CHECK_MESSAGE(sent < limit, "the server reads nothing, but the proxy took 80 MB. Where does it keep them?");
    c.end();
    go.set_value();
    CHECK(c.receive(1) != "x");
    r.stop();
    CHECK_MESSAGE(received == sent, "once the server reads, everything should arrive");
}

STAGE(7, "connections that are over are closed on both sides") {
    TestServer a(echo("a"));
    Running r({{.port = a.port()}}, {});
    for (int i = 0; i < 20; ++i) {
        Client c(r.proxy.port());
        CHECK(c.receive(2) == "a:");
        c.end();
        CHECK(c.receive() == "");
    }
    r.stop();
    CHECK_MESSAGE(r.pool.active(0) == 0, "the pool still counts connections that are long gone");
}

STAGE(8, "stopping lets open connections finish") {
    TestServer a(echo("a"));
    Running r({{.port = a.port()}}, {});
    Client c(r.proxy.port());
    CHECK(c.receive(2) == "a:");
    std::atomic<bool> returned = false;
    std::thread waiter([&] {
        r.stop();
        returned = true;
    });
    for (int i = 0; i < 20; ++i) {
        c.send("ping");
        CHECK(c.receive(4) == "ping");
    }
    CHECK_FALSE_MESSAGE(returned, "run() returned although a client is still connected");
    c.end();
    CHECK(c.receive() == "");
    waiter.join();
    CHECK(returned);
    CHECK(r.pool.active(0) == 0);
}
