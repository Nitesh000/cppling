// fake_clock: solution

#include "login_code.hpp"

#include <doctest/doctest.h>

#include <chrono>

using namespace std::chrono_literals;

TEST_CASE("a login code") {
    // An hour, not zero: a program that wrongly compares with "time zero" would be
    // lucky if our clock started there.
    auto now = std::chrono::steady_clock::time_point{} + 1h;
    LoginCode code("4711", [&] { return now; });

    SUBCASE("a new code works") {
        CHECK_FALSE(code.expired());
        CHECK(code.try_login("4711"));
    }

    SUBCASE("a wrong code doesn't, but the right one still works after it") {
        CHECK_FALSE(code.try_login("0000"));
        CHECK(code.try_login("4711"));
    }

    SUBCASE("it works until just before the 5 minutes are over") {
        now += 5min - 1ms;
        CHECK_FALSE(code.expired());
        CHECK(code.try_login("4711"));
    }

    SUBCASE("after exactly 5 minutes it is over") {
        now += 5min;
        CHECK(code.expired());
        CHECK_FALSE(code.try_login("4711"));
    }

    SUBCASE("it works only once") {
        REQUIRE(code.try_login("4711"));
        CHECK_FALSE(code.try_login("4711"));
    }

    SUBCASE("two mistakes are forgiven") {
        code.try_login("1");
        code.try_login("2");
        CHECK(code.try_login("4711"));
    }

    SUBCASE("three mistakes lock the code") {
        // The result of the lock is invisible until somebody tries the right code.
        // Tests often need such a last step to see what happened inside.
        code.try_login("1");
        code.try_login("2");
        code.try_login("3");
        CHECK_FALSE(code.try_login("4711"));
    }
}
