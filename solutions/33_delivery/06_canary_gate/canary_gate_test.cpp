// canary_gate: solution

#include "canary_gate.hpp"

#include <doctest/doctest.h>

// Names for the values that don't matter keep the eye on those that do.
constexpr Group old_ok{.requests = 10'000, .errors = 0, .p99_ms = 80};

TEST_CASE("a healthy canary is promoted") {
    CHECK((judge(old_ok, {.requests = 500, .errors = 0, .p99_ms = 82}) == Verdict::Promote));
}

TEST_CASE("without enough requests it waits") {
    CHECK((judge(old_ok, {.requests = 0}) == Verdict::Wait));
    CHECK((judge(old_ok, {.requests = 99}) == Verdict::Wait));
    CHECK((judge(old_ok, {.requests = 100}) == Verdict::Promote));
    // 9 % errors, but only 9 of them: that can still be bad luck.
    CHECK((judge(old_ok, {.requests = 99, .errors = 9}) == Verdict::Wait));
}

TEST_CASE("ten errors are enough to know, however few requests there were") {
    CHECK((judge(old_ok, {.requests = 99, .errors = 10}) == Verdict::RollBack));
    CHECK((judge(old_ok, {.requests = 10, .errors = 10}) == Verdict::RollBack));
    // With many requests, ten errors are nothing special.
    CHECK((judge(old_ok, {.requests = 10'000, .errors = 10}) == Verdict::Promote));
}

TEST_CASE("the error rate may be one point higher, but not more") {
    CHECK((judge(old_ok, {.requests = 1000, .errors = 10}) == Verdict::Promote));
    CHECK((judge(old_ok, {.requests = 1000, .errors = 11}) == Verdict::RollBack));
}

TEST_CASE("the error rate is compared with the old version") {
    const Group old_bad{.requests = 1000, .errors = 50, .p99_ms = 80};  // 5 %
    CHECK((judge(old_bad, {.requests = 1000, .errors = 60}) == Verdict::Promote));
    CHECK((judge(old_bad, {.requests = 1000, .errors = 61}) == Verdict::RollBack));
    // The groups never have the same size in real life.
    CHECK((judge(old_bad, {.requests = 200, .errors = 12}) == Verdict::Promote));
    CHECK((judge(old_bad, {.requests = 200, .errors = 13}) == Verdict::RollBack));
}

TEST_CASE("the canary may not be much slower") {
    CHECK((judge(old_ok, {.requests = 1000, .p99_ms = 120}) == Verdict::Promote));
    CHECK((judge(old_ok, {.requests = 1000, .p99_ms = 121}) == Verdict::RollBack));
    const Group quick{.requests = 1000, .p99_ms = 2};
    CHECK((judge(quick, {.requests = 1000, .p99_ms = 20}) == Verdict::Promote));
    CHECK((judge(quick, {.requests = 1000, .p99_ms = 21}) == Verdict::RollBack));
}

TEST_CASE("an old version without traffic isn't a problem") {
    CHECK((judge({}, {.requests = 1000, .errors = 10, .p99_ms = 5}) == Verdict::Promote));
    CHECK((judge({}, {.requests = 1000, .errors = 11, .p99_ms = 5}) == Verdict::RollBack));
}

// Fixed limits are a good start. Large companies use statistics here (is the
// difference more than chance?), and compare the canary with fresh servers of the
// OLD version, because a server that has just started is always a bit slower.
