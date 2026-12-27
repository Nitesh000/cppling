// leap_year: solution

#include "leap_year.hpp"

#include <doctest/doctest.h>

// The name of a test is a sentence about the behaviour. When it fails in a year,
// somebody reads this sentence first.
TEST_CASE("a year that can't be divided by 4 is a normal year") {
    CHECK_FALSE(is_leap_year(2023));
    // Even, but still not divisible by 4: catches code that checks `% 2`.
    CHECK_FALSE(is_leap_year(2022));
}

TEST_CASE("every fourth year is a leap year") {
    CHECK(is_leap_year(2024));
}

// The two century rules need one year each. 1900 and 2000 are the classic pair:
// real software got both of them wrong.
TEST_CASE("a year ending in 00 is normally not a leap year") {
    CHECK_FALSE(is_leap_year(1900));
}

TEST_CASE("every 400 years, a century is a leap year after all") {
    CHECK(is_leap_year(2000));
}

TEST_CASE("February depends on the year") {
    CHECK(days_in_month(2, 2023) == 28);
    CHECK(days_in_month(2, 2024) == 29);
}

// Twelve months are few enough to test them all. With more cases you would put
// the inputs and the expected results into a table and loop over it.
TEST_CASE("four months have 30 days") {
    CHECK(days_in_month(4, 2023) == 30);
    CHECK(days_in_month(6, 2023) == 30);
    CHECK(days_in_month(9, 2023) == 30);
    CHECK(days_in_month(11, 2023) == 30);
}

TEST_CASE("seven months have 31 days") {
    CHECK(days_in_month(1, 2023) == 31);
    CHECK(days_in_month(3, 2023) == 31);
    CHECK(days_in_month(5, 2023) == 31);
    CHECK(days_in_month(7, 2023) == 31);
    CHECK(days_in_month(8, 2023) == 31);
    CHECK(days_in_month(10, 2023) == 31);
    CHECK(days_in_month(12, 2023) == 31);
}

TEST_CASE("a month that doesn't exist has no days") {
    CHECK(days_in_month(0, 2023) == 0);
    CHECK(days_in_month(13, 2023) == 0);
}
