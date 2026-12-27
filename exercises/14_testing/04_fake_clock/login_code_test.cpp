// fake_clock: Take control of time
//
// How do you test something that takes 5 minutes? Not by waiting! Tests that sleep
// are slow, and sometimes they fail for no reason, on the day when the computer is
// busy. Such *flaky* tests are poison: people learn to ignore red.
//
// The way out: the code doesn't ask for the time itself. Somebody hands it a clock.
// In the real program that is the real clock. In a test it is a variable that you
// move as you like:
//
//     auto now = std::chrono::steady_clock::time_point{};
//     Timer timer([&] { return now; });      // looks at our variable, by reference
//     now += 90s;                            // a minute and a half, in no time
//     CHECK(timer.elapsed() == 90s);
//
// `90s` works after `using namespace std::chrono_literals;`, and so do 5min and 1ms.
// The 1ms is useful to stand directly before a border.
//
// YOUR TASK: test LoginCode. Read login_code.hpp first, then think of what could go
// wrong. The planted bugs will.
//
// Check it:  ./cppling check fake_clock
// Stuck?     ./cppling hint fake_clock

#include "login_code.hpp"

#include <doctest/doctest.h>

#include <chrono>

using namespace std::chrono_literals;

TEST_CASE("a login code") {
    auto now = std::chrono::steady_clock::time_point{};
    LoginCode code("4711", [&] { return now; });

    SUBCASE("a new code isn't expired") {
        CHECK_FALSE(code.expired());
    }

    // TODO: log in, wait, make mistakes ...
}
