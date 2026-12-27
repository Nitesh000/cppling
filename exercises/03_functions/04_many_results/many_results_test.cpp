#include "many_results.hpp"

#include <doctest/doctest.h>

#include <vector>

static void check_split(int total, int hours, int minutes, int seconds) {
    CAPTURE(total);
    const Duration d = split(total);
    CHECK(d.hours == hours);
    CHECK(d.minutes == minutes);
    CHECK(d.seconds == seconds);
}

TEST_CASE("split finds hours, minutes and seconds") {
    check_split(3725, 1, 2, 5);
    check_split(59, 0, 0, 59);
    check_split(60, 0, 1, 0);
    check_split(3600, 1, 0, 0);
    check_split(0, 0, 0, 0);
    check_split(100000, 27, 46, 40);
}

TEST_CASE("clock_text looks like a clock") {
    CHECK(clock_text(3725) == "1:02:05");
    CHECK(clock_text(0) == "0:00:00");
    CHECK(clock_text(45296) == "12:34:56");
}

static void check_range(const std::vector<int>& temperatures, int lowest, int highest) {
    const auto [low, high] = find_range(temperatures);
    CHECK(low == lowest);
    CHECK(high == highest);
}

TEST_CASE("find_range finds the lowest and the highest value") {
    check_range({12, 25, 8, 19}, 8, 25);
    check_range({1, 2, 3}, 1, 3);
    check_range({3, 2, 1}, 1, 3);
}

TEST_CASE("one value is the lowest and the highest") { check_range({7}, 7, 7); }

TEST_CASE("a cold winter: all values are below zero") { check_range({-5, -20, -3}, -20, -3); }

TEST_CASE("a hot summer: all values are far above zero") { check_range({31, 38, 35}, 31, 38); }

TEST_CASE("an empty list gives 0 and 0") { check_range({}, 0, 0); }
