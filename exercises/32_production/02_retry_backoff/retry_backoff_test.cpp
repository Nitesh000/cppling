#include "retry_backoff.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std::chrono_literals;

namespace {
struct Fake {
    milliseconds t{5'000};
    double r = 0.999999;
    std::vector<long> waits;
    Env env{[this] { return t; }, [this](milliseconds d) { waits.push_back(static_cast<long>(d.count())); t += d; }, [this] { return r; }};
};
std::string list(const std::vector<long>& v) {
    std::string s;
    for (long x : v) s += std::to_string(x) + " ";
    return s;
}
// Fails n times, then returns "ok".
auto fails(int n, int& calls) {
    return [n, &calls]() -> std::string {
        if (++calls <= n) throw std::runtime_error("error " + std::to_string(calls));
        return "ok";
    };
}
}  // namespace

TEST_CASE("success at once needs no waiting") {
    Fake f;
    int calls = 0;
    CHECK(retry({}, f.env, fails(0, calls)) == "ok");
    CHECK(calls == 1);
    CHECK(f.waits.empty());
}

TEST_CASE("the wait doubles up to the maximum") {
    Fake f;
    int calls = 0;
    CHECK(retry({.attempts = 7, .base = 100ms, .max = 1000ms}, f.env, fails(6, calls)) == "ok");
    CHECK(list(f.waits) == "99 199 399 799 999 999 ");
}

TEST_CASE("jitter uses the whole range from zero") {
    Fake f;
    int calls = 0;
    f.r = 0.25;
    CHECK(retry({.base = 100ms}, f.env, fails(2, calls)) == "ok");
    CHECK(list(f.waits) == "25 50 ");
    f.waits.clear();
    calls = 0;
    f.r = 0;
    CHECK(retry({}, f.env, fails(1, calls)) == "ok");
    CHECK(list(f.waits) == "0 ");
}

TEST_CASE("after the last attempt the last error is thrown, without another wait") {
    Fake f;
    int calls = 0;
    CHECK_THROWS_WITH_AS(retry({.attempts = 3}, f.env, fails(99, calls)), "error 3", std::runtime_error);
    CHECK(calls == 3);
    CHECK(f.waits.size() == 2);
}

TEST_CASE("the exception keeps its type") {
    Fake f;
    CHECK_THROWS_AS(retry({.attempts = 2}, f.env, []() -> int { throw std::out_of_range("x"); }), std::out_of_range);
    int calls = 0;
    CHECK_THROWS_AS(retry({.attempts = 2}, f.env, [&]() -> int { ++calls; throw 42; }), int);
    CHECK_MESSAGE(calls == 2, "every exception except Permanent is tried again");
}

TEST_CASE("a permanent error is not tried again") {
    Fake f;
    int calls = 0;
    CHECK_THROWS_AS(retry({}, f.env, [&]() -> int { ++calls; throw Permanent("wrong password"); }), Permanent);
    CHECK(calls == 1);
    CHECK(f.waits.empty());
}

TEST_CASE("the budget includes the time that the attempts take") {
    Fake f;
    int calls = 0;
    auto slow = [&]() -> int { ++calls; f.t += 400ms; throw std::runtime_error("timeout"); };
    // 400 | wait 99 | 899 | wait 199 | 1498 | a wait of 399 would be too much
    CHECK_THROWS_AS(retry({.attempts = 50, .base = 100ms, .budget = 1800ms}, f.env, slow), std::runtime_error);
    CHECK(calls == 3);
    CHECK_MESSAGE(list(f.waits) == "99 199 ", "don't wait if there is no time for another attempt afterwards");
}

TEST_CASE("a thousand attempts don't overflow") {
    Fake f;
    int calls = 0;
    CHECK(retry({.attempts = 1000, .base = 1ms, .max = 50ms, .budget = 1h}, f.env, fails(999, calls)) == "ok");
    CHECK(calls == 1000);
    CHECK(f.waits.back() == 49);
}

TEST_CASE("results that can only be moved, and no result at all") {
    Fake f;
    CHECK(*retry({}, f.env, [] { return std::make_unique<int>(3); }) == 3);
    int calls = 0;
    retry({}, f.env, [&] { ++calls; });
    CHECK(calls == 1);
}
