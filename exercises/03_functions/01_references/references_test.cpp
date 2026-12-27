#include "references.hpp"

#include <doctest/doctest.h>

TEST_CASE("add_points changes the score of the caller") {
    int score{100};
    add_points(score, 20);
    CHECK_MESSAGE(score == 120, "the caller's score should be 120 after adding 20 to 100");
    add_points(score, -50);
    CHECK_MESSAGE(score == 70, "and 70 after taking 50 away again");
}

TEST_CASE("the points to add can be a plain number or a constant") {
    const int bonus{5};
    int score{0};
    add_points(score, bonus);
    CHECK(score == 5);
}

TEST_CASE("swap_values swaps the variables of the caller") {
    int left{1};
    int right{2};
    swap_values(left, right);
    CHECK_MESSAGE(left == 2, "left should hold what was in right");
    CHECK_MESSAGE(right == 1, "right should hold what was in left");
}

TEST_CASE("last_digit leaves the number of the caller alone") {
    int year{1237};
    CHECK(last_digit(year) == 7);
    CHECK_MESSAGE(year == 1237, "looking at a number must not change it");
}

TEST_CASE("count_spaces counts") {
    const Report report{"a very short report"};
    CHECK(count_spaces(report) == 3);
    CHECK(count_spaces(Report{""}) == 0);
}

TEST_CASE("count_spaces doesn't copy the report") {
    const Report report{"imagine ten thousand pages here"};
    Report::copies = 0;
    count_spaces(report);
    CHECK_MESSAGE(Report::copies == 0, "the whole report was copied just to look at it");
}
