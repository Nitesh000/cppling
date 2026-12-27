#include "measure_time.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <cstddef>
#include <vector>

namespace {
// A clock that only moves when somebody tells it to.
struct FakeClock {
    using duration = std::chrono::nanoseconds;
    using rep = duration::rep;
    using period = duration::period;
    using time_point = std::chrono::time_point<FakeClock>;
    static constexpr bool is_steady = true;
    static inline duration current{0};
    static inline int looks = 0;
    static time_point now() {
        ++looks;
        return time_point(current);
    }
};

// The time that each call takes, in ns. After the last entry, calls take 0 ns.
struct Script {
    std::vector<int> ns;
    std::size_t calls = 0;
    void operator()() {
        if (calls < ns.size()) FakeClock::current += std::chrono::nanoseconds(ns[calls]);
        ++calls;
    }
};

Measurement run(Script& script, Options o) {
    FakeClock::looks = 0;
    return measure<FakeClock>(script, o);
}
}  // namespace

TEST_CASE("the work is called warmup + samples * iterations times") {
    Script s;
    run(s, {.warmup = 7, .samples = 5, .iterations = 10});
    CHECK(s.calls == 57);
}

TEST_CASE("the clock is read only around each sample") {
    Script s;
    run(s, {.warmup = 7, .samples = 5, .iterations = 10});
    CHECK_MESSAGE(FakeClock::looks == 10, "two looks per sample. Looking at the clock takes longer than many functions");
}

TEST_CASE("the result is the time of one call") {
    Script s{.ns = std::vector<int>(100, 40)};
    auto m = run(s, {.warmup = 0, .samples = 4, .iterations = 25});
    CHECK(m.best == doctest::Approx(40));
    CHECK(m.median == doctest::Approx(40));
}

TEST_CASE("fractions of a nanosecond are not lost") {
    Script s{.ns = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}};
    auto m = run(s, {.warmup = 0, .samples = 3, .iterations = 4});
    CHECK(m.median == doctest::Approx(0.25));
}

TEST_CASE("slow first calls don't count") {
    Script s{.ns = {5000, 900, 10, 10, 10}};
    auto m = run(s, {.warmup = 2, .samples = 3, .iterations = 1});
    CHECK(m.best == doctest::Approx(10));
    CHECK(m.median == doctest::Approx(10));
}

TEST_CASE("the median is the middle one after sorting") {
    Script s{.ns = {105, 890, 102, 103, 104}};
    auto m = run(s, {.warmup = 0, .samples = 5, .iterations = 1});
    CHECK(m.best == doctest::Approx(102));
    CHECK_MESSAGE(m.median == doctest::Approx(104), "one interrupted sample must not change the picture");
}

TEST_CASE("with an even number of samples, the median lies between the two in the middle") {
    Script s{.ns = {10, 40, 20, 1000}};
    auto m = run(s, {.warmup = 0, .samples = 4, .iterations = 1});
    CHECK(m.median == doctest::Approx(30));
}

TEST_CASE("it works with the real clock") {
    int calls = 0;
    auto m = measure([&] { keep(++calls); }, {.warmup = 1, .samples = 3, .iterations = 100});
    CHECK(calls == 301);
    CHECK(m.best >= 0);
    CHECK(m.median >= m.best);
}

TEST_CASE("the verdict compares the medians") {
    CHECK(verdict({.best = 1, .median = 200}, {.best = 1, .median = 100}) == "2.0x faster");
    CHECK(verdict({.best = 1, .median = 100}, {.best = 1, .median = 150}) == "1.5x slower");
    CHECK(verdict({.best = 1, .median = 100}, {.best = 1, .median = 8}) == "12.5x faster");
    CHECK(verdict({.best = 1, .median = 100}, {.best = 9, .median = 110}) == "1.1x slower");
}

TEST_CASE("small differences are noise") {
    CHECK(verdict({.best = 1, .median = 100}, {.best = 1, .median = 100}) == "no clear difference");
    CHECK(verdict({.best = 1, .median = 100}, {.best = 1, .median = 104}) == "no clear difference");
    CHECK(verdict({.best = 1, .median = 104}, {.best = 1, .median = 100}) == "no clear difference");
}
