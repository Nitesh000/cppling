#include "static_analysis.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>

TEST_CASE("every level has its points") {
    CHECK(points(Level::info) == 1);
    CHECK(points(Level::warning) == 5);
    CHECK(points(Level::error) == 50);
}

TEST_CASE("the largest value can be anywhere") {
    CHECK(largest({3}) == 3);
    CHECK(largest({3, 9, 4}) == 9);
    CHECK(largest({-5, -2, -7}) == -2);
}

TEST_CASE("looking for a customer") {
    CHECK(is_customer({10, 20, 30}, 20));
    CHECK_FALSE(is_customer({10, 20, 30}, 40));
    CHECK_FALSE(is_customer({10, 20}, 0));
    CHECK(is_customer({5, 0}, 0));
}

TEST_CASE("texts that are too long") {
    CHECK(too_long("hello", 4));
    CHECK_FALSE(too_long("hello", 5));
    CHECK_FALSE(too_long("", 0));
    CHECK_MESSAGE(too_long("", -1), "with a negative limit everything is too long, even an empty text");
}

TEST_CASE("the size of a file of 5 terabytes") {
    CHECK(kilobytes(2047) == 1);
    CHECK(kilobytes(std::int64_t{5'000'000'000'000}) == 4'882'812'500);
}

TEST_CASE("a file is closed when its sink is deleted") {
    int closed = 0;
    {
        auto sink = open_file(closed);
        sink->write("hello");
        CHECK(closed == 0);
    }
    CHECK(closed == 1);
}
