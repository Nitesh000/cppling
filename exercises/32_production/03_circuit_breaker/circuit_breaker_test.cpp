#include "circuit_breaker.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>
#include <latch>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono_literals;

namespace {
struct Fixture {
    std::atomic<long> t{1000};
    CircuitBreaker b{3, 100ms, [this] { return std::chrono::milliseconds(t.load()); }};
    std::atomic<int> calls = 0;

    std::string good() { return run([] { return 1; }); }
    std::string bad() { return run([]() -> int { throw std::runtime_error("down"); }); }
    template <class F>
    std::string run(F f) {
        try {
            b.call([&] { ++calls; return f(); });
            return "ok";
        } catch (const CircuitOpen&) {
            return "refused";
        } catch (const std::runtime_error& e) {
            return e.what();
        }
    }
    void open() { for (int i = 0; i < 3; ++i) bad(); }
};
}  // namespace

TEST_CASE("results and errors go through while it's closed") {
    Fixture f;
    CHECK(f.b.call([] { return std::string("hi"); }) == "hi");
    CHECK(f.bad() == "down");
    int n = 0;
    f.b.call([&] { ++n; });
    CHECK(n == 1);
}

TEST_CASE("it opens after 3 failures in a row") {
    Fixture f;
    f.open();
    CHECK(f.calls == 3);
    CHECK(f.good() == "refused");
    CHECK_MESSAGE(f.calls == 3, "a refused call must not reach the server");
}

TEST_CASE("a success in between resets the count") {
    Fixture f;
    for (int i = 0; i < 5; ++i) {
        f.bad();
        f.bad();
        CHECK(f.good() == "ok");
    }
}

TEST_CASE("after the cooldown a good trial closes it again") {
    Fixture f;
    f.open();
    f.t += 99;
    CHECK(f.good() == "refused");
    f.t += 1;
    CHECK(f.good() == "ok");
    f.bad();
    f.bad();
    CHECK_MESSAGE(f.good() == "ok", "closed means that it counts from zero again");
}

TEST_CASE("a failed trial opens it for another cooldown") {
    Fixture f;
    f.open();
    f.t += 100;
    CHECK(f.bad() == "down");
    CHECK(f.good() == "refused");
    f.t += 99;
    CHECK(f.good() == "refused");
    f.t += 1;
    CHECK(f.good() == "ok");
}

TEST_CASE("only one trial at a time") {
    Fixture f;
    f.open();
    f.t += 500;
    std::string inner;
    CHECK(f.run([&] { inner = f.good(); return 0; }) == "ok");
    CHECK_MESSAGE(inner == "refused", "while the trial is running, all other calls are refused");
}

TEST_CASE("calls run at the same time") {
    Fixture f;
    std::latch both(2);
    // Each call waits for the other one. With a lock around the action, that would hang.
    std::thread other([&] { f.run([&] { both.arrive_and_wait(); return 0; }); });
    CHECK(f.run([&] { both.arrive_and_wait(); return 0; }) == "ok");
    other.join();
}

TEST_CASE("a late success from before doesn't close an open breaker") {
    Fixture f;
    CHECK(f.run([&] { f.open(); return 0; }) == "ok");
    CHECK_MESSAGE(f.good() == "refused", "that call began before the breaker opened");
}

TEST_CASE("a late failure from before doesn't disturb") {
    Fixture f;
    f.run([&]() -> int {
        f.open();
        f.t += 60;
        throw std::runtime_error("late");
    });
    f.t += 40;
    CHECK_MESSAGE(f.good() == "ok", "the cooldown began when the breaker opened, not at the late failure");

    f.run([&]() -> int {
        f.open();
        f.t += 100;
        CHECK(f.good() == "ok");  // closed again
        throw std::runtime_error("late");
    });
    f.bad();
    f.bad();
    CHECK_MESSAGE(f.good() == "ok", "a failure from an earlier closed phase doesn't count in this one");
}

TEST_CASE("many threads") {
    Fixture f;
    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i)
        threads.emplace_back([&f, i] {
            for (int n = 0; n < 500; ++n) (n + i) % 3 ? f.bad() : f.good();
        });
    for (auto& t : threads) t.join();
    f.t += 1000;
    CHECK(f.good() == "ok");
}
