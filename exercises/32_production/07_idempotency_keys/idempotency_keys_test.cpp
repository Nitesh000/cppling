#include "idempotency_keys.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <latch>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono_literals;

namespace {
struct Fixture {
    std::atomic<long> t{0};
    IdempotentRunner r{60s, [this] { return std::chrono::seconds(t.load()); }};
    std::atomic<int> charges = 0;

    std::string pay(const std::string& key, const std::string& request = "10 euros") {
        return r.run(key, request, [this] { return "receipt " + std::to_string(++charges); });
    }
};
}  // namespace

TEST_CASE("the second request gets the first answer") {
    Fixture f;
    CHECK(f.pay("k1") == "receipt 1");
    CHECK(f.pay("k1") == "receipt 1");
    CHECK_MESSAGE(f.charges == 1, "the card was charged more than once");
    CHECK(f.pay("k2") == "receipt 2");
    CHECK(f.r.size() == 2);
}

TEST_CASE("a key belongs to one request") {
    Fixture f;
    f.pay("k1", "10 euros");
    CHECK_THROWS_AS(f.pay("k1", "9999 euros"), KeyReused);
    CHECK(f.charges == 1);
}

TEST_CASE("old results are forgotten") {
    Fixture f;
    f.pay("k1");
    f.pay("k2");
    f.t = 59;
    CHECK(f.pay("k1") == "receipt 1");
    f.t = 60;
    CHECK_MESSAGE(f.pay("k3") == "receipt 3", "a new key");
    CHECK_MESSAGE(f.r.size() == 1, "k1 and k2 are 60 seconds old, so they must be gone");
    CHECK(f.pay("k1") == "receipt 4");
}

TEST_CASE("after an error the client may try again") {
    Fixture f;
    CHECK_THROWS_WITH_AS(f.r.run("k", "x", []() -> std::string { throw std::runtime_error("bank is down"); }), "bank is down", std::runtime_error);
    CHECK(f.r.size() == 0);
    CHECK(f.pay("k", "another request") == "receipt 1");
}

TEST_CASE("the lifetime begins when the action has finished") {
    Fixture f;
    f.r.run("slow", "x", [&] {
        f.t += 100;
        CHECK_MESSAGE(f.pay("other") == "receipt 1", "an action may use other keys");
        CHECK_MESSAGE(f.r.size() == 2, "a running action must not be forgotten");
        return std::string("done");
    });
    f.t += 59;
    CHECK(f.r.run("slow", "x", [] { return std::string("again"); }) == "done");
}

TEST_CASE("eight threads with the same key charge once") {
    for (int round = 0; round < 100; ++round) {
        Fixture f;
        std::latch start(8);
        std::vector<std::string> answers(8);
        std::vector<std::thread> threads;
        for (int i = 0; i < 8; ++i)
            threads.emplace_back([&, i] {
                start.arrive_and_wait();
                answers[static_cast<std::size_t>(i)] = f.pay("k");
            });
        for (auto& t : threads) t.join();
        REQUIRE_MESSAGE(f.charges == 1, "a repetition came while the first request was running");
        for (auto& a : answers) CHECK(a == "receipt 1");
    }
}

TEST_CASE("while an action is running") {
    Fixture f;
    std::latch running(1), finish(1);
    std::thread first([&] {
        CHECK_THROWS_AS(f.r.run("k", "x",
                                [&]() -> std::string {
                                    running.count_down();
                                    finish.wait();
                                    throw std::runtime_error("no");
                                }),
                        std::runtime_error);
    });
    running.wait();
    CHECK_MESSAGE(f.pay("other") == "receipt 1", "other keys must not wait");
    CHECK_THROWS_AS(f.r.run("k", "y", [] { return std::string(); }), KeyReused);
    finish.count_down();
    first.join();
}
