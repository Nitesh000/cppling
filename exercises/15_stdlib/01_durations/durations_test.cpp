#include "durations.hpp"

#include <doctest/doctest.h>

#include <chrono>

using namespace std::chrono_literals;

TEST_CASE("laps are added up") {
    CHECK(total({61'200ms, 59'900ms, 1ms}).count() == 121'101);
    CHECK(total({}).count() == 0);
    CHECK_MESSAGE(total({500h, 500h}) == 1000h, "1000 hours are more milliseconds than an int can hold");
}

TEST_CASE("a clock shows hours, minutes and seconds") {
    CHECK(clock_text(3725s) == "1:02:05");
    CHECK(clock_text(59s) == "0:00:59");
    CHECK(clock_text(0s) == "0:00:00");
    CHECK(clock_text(1h - 1s) == "0:59:59");
    CHECK_MESSAGE(clock_text(30h) == "30:00:00", "the hours don't stop at 24");
}

TEST_CASE("a minute that has begun is billed") {
    CHECK(billed_minutes(0ms) == 0);
    CHECK(billed_minutes(1ms) == 1);
    CHECK(billed_minutes(60s) == 1);
    CHECK(billed_minutes(60s + 1ms) == 2);
    CHECK(billed_minutes(1h) == 60);
}

TEST_CASE("speed is distance divided by time") {
    CHECK(kmh(100, 1h) == doctest::Approx(100));
    CHECK_MESSAGE(kmh(42.195, 2h + 30min) == doctest::Approx(16.878), "two and a half hours, not two");
    CHECK(kmh(0.1, 10s) == doctest::Approx(36));
}

TEST_CASE("a timeout") {
    const auto start = std::chrono::steady_clock::time_point{} + 5h;
    CHECK_FALSE(timed_out(start, start, 200ms));
    CHECK_FALSE(timed_out(start, start + 199ms, 200ms));
    CHECK_MESSAGE(!timed_out(start, start + 200ms - 1ns, 200ms), "one nanosecond is missing");
    CHECK(timed_out(start, start + 200ms, 200ms));
    CHECK(timed_out(start, start + 1h, 200ms));
}
