#include "http_retry.hpp"

#include <doctest/doctest.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "running.hpp"

namespace {
using namespace std::chrono_literals;

// Plays a list of answers and notes how long the client wanted to sleep.
struct Stage {
    std::vector<std::optional<Answer>> script;  // the last one is repeated
    int calls = 0;
    std::vector<long> slept = {};

    std::optional<Answer> run(const Call& call, const Policy& policy = {}) {
        return send_with_retry(
            [this](const Call&) {
                if (++calls > 50) throw std::runtime_error("50 attempts and still no end");
                return script[std::min<std::size_t>(static_cast<std::size_t>(calls), script.size()) - 1];
            },
            call, policy, [this](Milliseconds t) { slept.push_back(static_cast<long>(t.count())); });
    }
};
using Longs = std::vector<long>;
Answer status(int s) { return {s, "body " + std::to_string(s)}; }
}  // namespace

TEST_CASE("a good answer comes back at once") {
    for (int s : {200, 201, 204, 301}) {
        CAPTURE(s);
        Stage stage{{status(s)}};
        auto a = stage.run({"GET"});
        REQUIRE(a.has_value());
        CHECK(a->status == s);
        CHECK(stage.calls == 1);
        CHECK(stage.slept.empty());
    }
}

TEST_CASE("a hiccup is repaired, with growing pauses") {
    Stage stage{{std::nullopt, status(503), status(502), status(200)}};
    auto a = stage.run({"GET"});
    REQUIRE(a.has_value());
    CHECK(a->status == 200);
    CHECK(stage.calls == 4);
    CHECK(stage.slept == Longs{100, 200, 400});
}

TEST_CASE("it gives up and returns the last answer") {
    Stage stage{{status(504), status(503)}};
    auto a = stage.run({"GET"}, {.attempts = 3, .first_delay = 10ms, .max_delay = 1000ms});
    REQUIRE(a.has_value());
    CHECK(a->status == 503);
    CHECK(stage.calls == 3);
    CHECK_MESSAGE((stage.slept == Longs{10, 20}), "there is nothing to wait for after the last attempt");
    Stage silent{{std::nullopt}};
    CHECK(!silent.run({"GET"}).has_value());
    CHECK(silent.calls == 4);
}

TEST_CASE("the pauses have a maximum") {
    Stage stage{{status(503)}};
    stage.run({"GET"}, {.attempts = 45, .first_delay = 100ms, .max_delay = 500ms});
    REQUIRE(stage.slept.size() == 44);
    CHECK(Longs(stage.slept.begin(), stage.slept.begin() + 5) == Longs{100, 200, 400, 500, 500});
    CHECK_MESSAGE(stage.slept.back() == 500, "doubling 44 times: did a number overflow?");
}

TEST_CASE("mistakes of the client are not repeated") {
    for (int s : {400, 401, 404, 409, 422, 500, 501}) {
        CAPTURE(s);
        Stage stage{{status(s)}};
        auto a = stage.run({"GET"});
        REQUIRE(a.has_value());
        CHECK(a->status == s);
        CHECK(stage.calls == 1);
    }
}

TEST_CASE("only idempotent methods are repeated") {
    for (std::string m : {"GET", "HEAD", "PUT", "DELETE", "OPTIONS"}) {
        CAPTURE(m);
        Stage stage{{std::nullopt, status(200)}};
        stage.run({m});
        CHECK(stage.calls == 2);
    }
    for (std::string m : {"POST", "PATCH"}) {
        CAPTURE(m);
        Stage stage{{std::nullopt, status(200)}};
        CHECK(!stage.run({m}).has_value());
        CHECK_MESSAGE(stage.calls == 1, "a customer may just have paid twice");
    }
    Stage with_key{{status(503), status(200)}};
    with_key.run({"POST", "/payments", {{"Idempotency-Key", "k1"}}});
    CHECK_MESSAGE(with_key.calls == 2, "with a key the server recognises the repetition");
}

TEST_CASE("the server may say how long to wait") {
    Policy policy{.attempts = 5, .first_delay = 100ms, .max_delay = 5000ms};
    Stage stage{{Answer{429, "", {{"Retry-After", "3"}}}, Answer{503, "", {{"Retry-After", "60"}}}, Answer{503, "", {{"Retry-After", "soon"}}}, status(200)}};
    stage.run({"GET"}, policy);
    CHECK_MESSAGE((stage.slept == Longs{3000, 5000, 400}), "3 s as asked, 60 s limited to 5 s, and the usual 400 ms for a text that is no number");
    Stage huge{{Answer{503, "", {{"Retry-After", "99999999999999999"}}}, status(200)}};
    huge.run({"GET"}, policy);
    REQUIRE(huge.slept.size() == 1);
    CHECK(huge.slept[0] >= 100);
    CHECK(huge.slept[0] <= 5000);
}

TEST_CASE("with a real server that recovers") {
    std::atomic<int> requests = 0;
    Running server([&](httplib::Server& s) {
        s.Get("/", [&](const httplib::Request&, httplib::Response& r) {
            if (++requests < 3) r.status = 503;
            else r.set_content("back again", "text/plain");
        });
    });
    auto a = send_with_retry(http_transport("127.0.0.1", server.port(), 2000ms), {"GET", "/"}, {.attempts = 10, .first_delay = 1ms}, [](auto) {});
    REQUIRE(a.has_value());
    CHECK(a->body == "back again");
    CHECK(requests.load() == 3);
}

TEST_CASE("a server that never answers") {
    // The system accepts the connection for us, but nobody ever reads from it.
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    socklen_t size = sizeof address;
    REQUIRE(::bind(fd, reinterpret_cast<sockaddr*>(&address), size) == 0);
    REQUIRE(::listen(fd, 8) == 0);
    ::getsockname(fd, reinterpret_cast<sockaddr*>(&address), &size);
    auto start = std::chrono::steady_clock::now();
    auto a = http_transport("127.0.0.1", ntohs(address.sin_port), 100ms)({"GET", "/"});
    auto took = std::chrono::steady_clock::now() - start;
    ::close(fd);
    CHECK(!a.has_value());
    CHECK_MESSAGE(took < 2s, "the timeout was 100 ms, but the call took " << std::chrono::duration_cast<Milliseconds>(took).count() << " ms");
}
