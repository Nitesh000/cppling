#include "rate_limiter_hunt.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <string>

using namespace std::chrono_literals;

namespace {
struct Fixture {
    std::chrono::milliseconds t{1'000'000};
    RateLimiter r;
    Fixture(int per_second, int burst) : r(per_second, burst, [this] { return t; }) {}
    int allowed(const std::string& c, int tries) {
        int n = 0;
        for (int i = 0; i < tries; ++i) n += r.allow(c);
        return n;
    }
};
}  // namespace

TEST_CASE("a new client may use its whole burst, each client has its own") {
    Fixture f(2, 5);
    CHECK(f.allowed("ada", 10) == 5);
    CHECK(f.allowed("bob", 10) == 5);
    f.t += 1s;
    CHECK(f.allowed("ada", 10) == 2);
}

TEST_CASE("a bucket never holds more than the burst") {
    Fixture f(2, 5);
    f.allowed("ada", 5);
    f.t += 48h;
    CHECK(f.allowed("ada", 1000) == 5);
}

TEST_CASE("frequent questions don't lose parts of a token") {
    Fixture f(5, 1);
    CHECK(f.allowed("ada", 1) == 1);
    int n = 0;
    for (int i = 0; i < 100; ++i) {  // 10 seconds
        f.t += 100ms;
        n += f.allowed("ada", 1);
    }
    CHECK_MESSAGE(n == 50, "5 per second in 10 seconds");
}

TEST_CASE("a clock that goes back takes nothing away") {
    Fixture f(2, 5);
    f.allowed("ada", 2);
    f.t -= 10s;
    CHECK(f.allowed("ada", 10) == 3);
    f.t += 1s;
    CHECK_MESSAGE(f.allowed("ada", 10) == 2, "from the new time on, tokens drip in as usual");
}

TEST_CASE("retry_after is exact") {
    Fixture f(3, 2);
    CHECK(f.r.retry_after("ada") == 0ms);
    f.allowed("ada", 2);
    const auto wait = f.r.retry_after("ada");
    CHECK_MESSAGE(wait == 334ms, "one token needs 333.33 ms, so after 333 ms it isn't there yet");
    f.t += wait - 1ms;
    CHECK(f.r.retry_after("ada") == 1ms);
    CHECK_FALSE(f.r.allow("ada"));
    f.t += 1ms;
    CHECK(f.r.allow("ada"));
}

TEST_CASE("cleanup forgets clients that have a full bucket by now") {
    Fixture f(1, 3);
    for (int i = 0; i < 20; ++i) f.r.allow("c" + std::to_string(i));
    CHECK(f.r.clients() == 20);
    f.r.cleanup();
    CHECK_MESSAGE(f.r.clients() == 20, "their buckets aren't full, they must not be forgotten");
    f.t += 1s;
    f.allowed("busy", 3);
    f.r.cleanup();
    CHECK_MESSAGE(f.r.clients() == 1, "after a second the 20 buckets are full, although nobody asked for them");
    CHECK(f.allowed("busy", 3) == 0);
}

TEST_CASE("the limiter cleans up by itself") {
    Fixture f(1000, 1);
    for (int i = 0; i < 20'000; ++i) {
        f.t += 10ms;
        f.r.allow("client " + std::to_string(i));
    }
    CHECK_MESSAGE(f.r.clients() <= 1001, "20000 different clients must not stay in memory");
}
