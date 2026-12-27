#include "mini_redis.hpp"

#include <sys/time.h>

#include <atomic>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "stages.hpp"

namespace {

std::string encode(const Request& request) {
    std::vector<std::string> items;
    for (const auto& r : request) items.push_back(reply::bulk(r));
    return reply::array(items);
}

Request words(const std::string& line) {
    std::istringstream in(line);
    Request out;
    for (std::string w; in >> w;) out.push_back(w);
    return out;
}

// Replies are easier to read with "|" for line breaks.
std::string show(std::string text) {
    for (std::size_t at; (at = text.find("\r\n")) != std::string::npos;) text.replace(at, 2, "|");
    return text;
}

std::string show(const std::optional<Request>& request) {
    if (!request) return "incomplete";
    std::string out;
    for (const auto& r : *request) out += "[" + show(r) + "]";
    return out;
}

struct Db {
    Database db;
    Millis now = 1'000'000;
    std::string operator()(const std::string& line) { return show(db.run(words(line), now)); }
};

// Runs a server in a thread, and stops it at the end of the test.
struct Running {
    std::atomic<Millis> now = 1000;
    Server server{[this] { return now.load(); }};
    std::thread thread{[this] { server.run(); }};
    ~Running() {
        server.stop();
        thread.join();
    }
};

struct Client {
    net::Fd socket;
    explicit Client(const Running& r) : socket(::socket(AF_INET, SOCK_STREAM, 0)) {
        const timeval limit{3, 0};  // no answer after 3 seconds means there is none
        ::setsockopt(socket.get(), SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port = htons(r.server.port());
        REQUIRE(::connect(socket.get(), reinterpret_cast<sockaddr*>(&address), sizeof address) == 0);
    }
    void send(std::string text) {
        while (!text.empty())
            if (net::write_some(socket, text) == net::Io::closed) return;
    }
    // Reads exactly so many bytes, or fewer if the server closes or stays silent.
    std::string receive(std::size_t size) {
        std::string out;
        while (out.size() < size) {
            char chunk[4096];
            const auto n = ::recv(socket.get(), chunk, std::min(sizeof chunk, size - out.size()), 0);
            if (n <= 0) break;
            out.append(chunk, static_cast<std::size_t>(n));
        }
        return out;
    }
    bool closed_by_server() {
        char c;
        return ::recv(socket.get(), &c, 1, 0) == 0;
    }
    std::string ask(const std::string& line, const std::string& expected) {
        send(encode(words(line)));
        return receive(expected.size());
    }
};

}  // namespace

STAGE(1, "requests are read from the stream") {
    std::string buffer = encode({"SET", "name", "ada"});
    CHECK(show(parse_request(buffer)) == "[SET][name][ada]");
    CHECK_MESSAGE(buffer.empty(), "the request should be removed from the buffer");
    CHECK(show(parse_request(buffer)) == "incomplete");
    buffer = encode({"PING"}) + encode({"GET", "a"}) + "*1\r\n$4";
    CHECK(show(parse_request(buffer)) == "[PING]");
    CHECK(show(parse_request(buffer)) == "[GET][a]");
    CHECK(show(parse_request(buffer)) == "incomplete");
    CHECK_MESSAGE(buffer == "*1\r\n$4", "an incomplete request stays in the buffer");
    buffer = encode({"SET", "", "a\r\nb*$"});
    CHECK_MESSAGE(show(parse_request(buffer)) == "[SET][][a|b*$]", "texts may be empty or contain line breaks");
}

STAGE(1, "a request that arrives byte by byte") {
    const std::string whole = encode({"SET", "key", "some value"});
    std::string buffer;
    for (std::size_t i = 0; i < whole.size(); ++i) {
        CAPTURE(i);
        CHECK(show(parse_request(buffer)) == "incomplete");
        CHECK(buffer.size() == i);
        buffer += whole[i];
    }
    CHECK(show(parse_request(buffer)) == "[SET][key][some value]");
}

STAGE(1, "malformed requests are noticed at once") {
    for (std::string text : {"GET a\r\n", "*x\r\n", "*0\r\n", "*-1\r\n", "*2000\r\n", "*1\r\nPING", "*1\r\n$x\r\n", "*1\r\n$-1\r\n", "*1\r\n$99999999\r\n", "*1\r\n$4\r\nPINGxx", "*1\r\n$4\r\nPINGx",
                             "*11111111111111111111111111111111111111111111"}) {
        CAPTURE(text);
        CHECK_THROWS_AS(parse_request(text), ProtocolError);
    }
}

STAGE(2, "the first commands") {
    Db db;
    CHECK(db("PING") == "+PONG|");
    CHECK(db("ping hello") == "$5|hello|");
    CHECK(db("ECHO x") == "$1|x|");
    CHECK(db("GET name") == "$-1|");
    CHECK(db("SET name ada") == "+OK|");
    CHECK(db("get name") == "$3|ada|");
    CHECK(db("SeT name grace") == "+OK|");
    CHECK(db("GET name") == "$5|grace|");
    CHECK_MESSAGE(db("GET NAME") == "$-1|", "keys are case-sensitive, only commands aren't");
    CHECK(db("SET other 1") == "+OK|");
    CHECK(db("EXISTS name other nobody name") == ":3|");
    CHECK(db("DEL name nobody other name") == ":2|");
    CHECK(db("EXISTS name") == ":0|");
}

STAGE(2, "counting") {
    Db db;
    CHECK(db("INCR n") == ":1|");
    CHECK(db("INCR n") == ":2|");
    CHECK(db("GET n") == "$1|2|");
    db("SET n -5");
    CHECK(db("INCR n") == ":-4|");
    db("SET n 9223372036854775807");
    CHECK(db("INCR n") == "-ERR value is not an integer or out of range|");
    CHECK(db("GET n") == "$19|9223372036854775807|");
    db("SET n 12x");
    CHECK(db("INCR n") == "-ERR value is not an integer or out of range|");
}

STAGE(2, "mistakes of the client") {
    Db db;
    CHECK(db("Fly away") == "-ERR unknown command 'Fly'|");
    CHECK(db("GET") == "-ERR wrong number of arguments for 'get' command|");
    CHECK(db("Get a b") == "-ERR wrong number of arguments for 'get' command|");
    CHECK(db("SET a") == "-ERR wrong number of arguments for 'set' command|");
    CHECK(db("DEL") == "-ERR wrong number of arguments for 'del' command|");
    CHECK(db("PING a b") == "-ERR wrong number of arguments for 'ping' command|");
    CHECK(db("SET a b c") == "-ERR syntax error|");
    CHECK(db("GET a") == "$-1|");
}

STAGE(3, "keys that expire") {
    Db db;
    CHECK(db("TTL k") == ":-2|");
    db("SET k v");
    CHECK(db("TTL k") == ":-1|");
    CHECK(db("EXPIRE k 10") == ":1|");
    CHECK(db("TTL k") == ":10|");
    db.now += 1;
    CHECK_MESSAGE(db("TTL k") == ":10|", "9.999 seconds are rounded up");
    db.now += 9998;
    CHECK(db("GET k") == "$1|v|");
    CHECK(db("TTL k") == ":1|");
    db.now += 1;
    CHECK_MESSAGE(db("GET k") == "$-1|", "exactly 10 seconds are over");
    CHECK(db("TTL k") == ":-2|");
    CHECK(db("EXPIRE k 10") == ":0|");
    db("SET k v");
    CHECK(db("EXPIRE k 0") == ":1|");
    CHECK(db("EXISTS k") == ":0|");
    db("SET k v");
    CHECK_MESSAGE(db("EXPIRE k 9223372036854775807") == "-ERR invalid expire time|", "more than max_expiry");
    CHECK(db("EXPIRE k x") == "-ERR value is not an integer or out of range|");
}

STAGE(3, "SET with an expiry") {
    Db db;
    CHECK(db("SET k 5 px 1500") == "+OK|");
    CHECK(db("TTL k") == ":2|");
    CHECK(db("INCR k") == ":6|");
    CHECK_MESSAGE(db("TTL k") == ":2|", "INCR changes the value, not the expiry");
    db.now += 1500;
    CHECK(db("EXISTS k") == ":0|");
    CHECK_MESSAGE(db("DEL k") == ":0|", "an expired key can't be deleted, it's gone");
    CHECK(db("INCR k") == ":1|");
    CHECK_MESSAGE(db("TTL k") == ":-1|", "this is a new key, it has no expiry");
    db("SET k v PX 100");
    db("SET k w");
    CHECK_MESSAGE(db("TTL k") == ":-1|", "a plain SET removes the expiry");
    CHECK(db("SET k v PX 0") == "-ERR invalid expire time|");
    CHECK(db("SET k v PX 9223372036854775807") == "-ERR invalid expire time|");
    CHECK(db("SET k v PX abc") == "-ERR value is not an integer or out of range|");
    CHECK(db("SET k v PX") == "-ERR syntax error|");
    CHECK(db("SET k v XX 10") == "-ERR syntax error|");
    CHECK(db("GET k") == "$1|w|");
}

STAGE(3, "sweeping frees memory") {
    Db db;
    for (int i = 0; i < 100; ++i) db("SET k" + std::to_string(i) + " v PX " + std::to_string(i + 1));
    db("SET forever v");
    CHECK(db.db.size() == 101);
    db.db.sweep(db.now + 60);
    CHECK_MESSAGE(db.db.size() == 41, "60 keys have expired");
}

STAGE(4, "lists") {
    Db db;
    CHECK(db("RPUSH l a b") == ":2|");
    CHECK(db("LPUSH l c d") == ":4|");
    CHECK(db("LRANGE l 0 -1") == "*4|$1|d|$1|c|$1|a|$1|b|");
    CHECK(db("LRANGE l 1 2") == "*2|$1|c|$1|a|");
    CHECK(db("LRANGE l -2 100") == "*2|$1|a|$1|b|");
    CHECK(db("LRANGE l -100 0") == "*1|$1|d|");
    CHECK(db("LRANGE l 3 1") == "*0|");
    CHECK(db("LRANGE l 0 -100") == "*0|");
    CHECK(db("LRANGE nobody 0 -1") == "*0|");
    CHECK(db("LRANGE l x 1") == "-ERR value is not an integer or out of range|");
    CHECK(db("LLEN l") == ":4|");
    CHECK(db("LLEN nobody") == ":0|");
    CHECK(db("LPOP l") == "$1|d|");
    for (int i = 0; i < 3; ++i) db("LPOP l");
    CHECK(db("LPOP l") == "$-1|");
    CHECK_MESSAGE(db("EXISTS l") == ":0|", "a list without items is deleted");
    CHECK(db("EXISTS nobody") == ":0|");
}

STAGE(4, "a key has one type") {
    Db db;
    const std::string wrong = "-WRONGTYPE Operation against a key holding the wrong kind of value|";
    db("SET s x");
    db("RPUSH l x");
    for (const std::string line : {"GET l", "INCR l", "RPUSH s a", "LPOP s", "LLEN s", "LRANGE s 0 1"}) CHECK_MESSAGE(db(line) == wrong, "the command was " << line);
    CHECK(db("GET s") == "$1|x|");
    CHECK_MESSAGE(db("SET l now-a-string") == "+OK|", "SET replaces anything");
    CHECK(db("DEL l") == ":1|");
    db("RPUSH l x");
    CHECK(db("EXPIRE l 1") == ":1|");
    db.now += 1000;
    CHECK(db("RPUSH l y") == ":1|");
}

STAGE(5, "transactions") {
    Database db;
    Session a(db), b(db);
    auto on = [](Session& s, const std::string& line) { return show(s.run(words(line), 0)); };
    CHECK(on(a, "EXEC") == "-ERR EXEC without MULTI|");
    CHECK(on(a, "DISCARD") == "-ERR DISCARD without MULTI|");
    CHECK(on(a, "SET n 1") == "+OK|");
    CHECK(on(a, "multi") == "+OK|");
    CHECK(on(a, "INCR n") == "+QUEUED|");
    CHECK(on(a, "MULTI") == "-ERR MULTI calls can not be nested|");
    CHECK(on(a, "LPOP n") == "+QUEUED|");
    CHECK(on(a, "INCR n") == "+QUEUED|");
    CHECK_MESSAGE(on(b, "GET n") == "$1|1|", "nothing has happened yet, and the other client isn't in the transaction");
    CHECK_MESSAGE(on(a, "exec") == "*3|:2|-WRONGTYPE Operation against a key holding the wrong kind of value|:3|", "a failed command doesn't stop the others");
    CHECK(on(a, "GET n") == "$1|3|");
    on(a, "MULTI");
    on(a, "SET n 100");
    CHECK(on(a, "DISCARD") == "+OK|");
    CHECK(on(a, "GET n") == "$1|3|");
    on(a, "MULTI");
    CHECK(on(a, "EXEC") == "*0|");
}

STAGE(6, "the server answers over TCP") {
    Running r;
    Client a(r), b(r);
    CHECK(a.ask("PING", "+PONG\r\n") == "+PONG\r\n");
    CHECK(a.ask("SET k v PX 500", "+OK\r\n") == "+OK\r\n");
    CHECK_MESSAGE(b.ask("GET k", "$1\r\nv\r\n") == "$1\r\nv\r\n", "all clients share the same data");
    r.now += 500;
    CHECK_MESSAGE(b.ask("GET k", "$-1\r\n") == "$-1\r\n", "the server should use the clock it was given");
    CHECK(a.ask("MULTI", "+OK\r\n") == "+OK\r\n");
    CHECK_MESSAGE(b.ask("PING", "+PONG\r\n") == "+PONG\r\n", "client a is in a transaction, client b isn't");
}

STAGE(6, "requests come in pieces, or many at once") {
    Running r;
    Client slow(r), fast(r);
    const std::string request = encode({"ECHO", "hello"});
    slow.send(request.substr(0, 9));
    CHECK_MESSAGE(fast.ask("PING", "+PONG\r\n") == "+PONG\r\n", "one client that is slow must not block the others");
    slow.send(request.substr(9));
    CHECK(slow.receive(11) == "$5\r\nhello\r\n");
    std::string many, expected;
    for (int i = 1; i <= 1000; ++i) {
        many += encode({"INCR", "n"});
        expected += reply::number(i);
    }
    fast.send(many);
    CHECK_MESSAGE((fast.receive(expected.size()) == expected), "1000 requests in one go should give 1000 answers in the right order");
}

STAGE(6, "answers that are larger than the socket's buffer") {
    Running r;
    Client a(r), b(r);
    const std::string big(1'000'000, 'x');
    a.send(encode({"SET", "big", big}));
    CHECK(a.receive(5) == "+OK\r\n");
    std::string requests;
    for (int i = 0; i < 20; ++i) requests += encode({"GET", "big"});
    a.send(requests);  // 20 MB of answers, which nobody reads yet
    CHECK_MESSAGE(b.ask("PING", "+PONG\r\n") == "+PONG\r\n", "a client that doesn't read its answers must not block the others");
    const std::string answer = reply::bulk(big);
    bool good = true;
    for (int i = 0; i < 20 && good; ++i) good = a.receive(answer.size()) == answer;
    CHECK_MESSAGE(good, "all 20 answers should arrive completely");
}

STAGE(6, "clients that leave or talk nonsense") {
    Running r;
    Client good(r);
    {
        Client vanishes(r);
        vanishes.send("*2\r\n$3\r\nGE");
    }
    Client nonsense(r);
    nonsense.send(encode({"PING"}) + "GET / HTTP/1.1\r\n\r\n");
    CHECK(nonsense.receive(28) == "+PONG\r\n-ERR Protocol error\r\n");
    CHECK_MESSAGE(nonsense.closed_by_server(), "after a protocol error the server should close the connection");
    CHECK(good.ask("PING", "+PONG\r\n") == "+PONG\r\n");
}

STAGE(6, "50 clients count together") {
    Running r;
    std::vector<std::thread> threads;
    std::atomic<int> answers = 0;
    std::vector<Client> clients;
    for (int i = 0; i < 50; ++i) clients.emplace_back(r);
    for (auto& client : clients)
        threads.emplace_back([&] {
            for (int n = 0; n < 20; ++n) {
                client.send(encode({"INCR", "total"}));
                std::string line;
                while (!line.ends_with("\r\n")) {
                    const std::string c = client.receive(1);
                    if (c.empty()) return;
                    line += c;
                }
                ++answers;
            }
        });
    for (auto& t : threads) t.join();
    CHECK(answers == 1000);
    CHECK(clients[0].ask("GET total", "$4\r\n1000\r\n") == "$4\r\n1000\r\n");
}
