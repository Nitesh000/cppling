#include "quiz_types.hpp"

#include <doctest/doctest.h>

// The real results are calculated here, by the very code you predicted.

TEST_CASE("question 1") {
    int a = 17 / 5;
    if (answer1 != a) FAIL_CHECK("question 1: wrong, think about what is left when both sides are whole numbers");
}

TEST_CASE("question 2") {
    double b = 17 / 5;
    if (answer2 != b) FAIL_CHECK("question 2: wrong, think about which happens first: the division or storing it in a double");
}

TEST_CASE("question 3") {
    double c = 17 / 5.0;
    if (answer3 != doctest::Approx(c)) FAIL_CHECK("question 3: wrong, think about what one double does to the division");
}

TEST_CASE("question 4") {
    int d = 1 / 2 * 10;
    if (answer4 != d) FAIL_CHECK("question 4: wrong, go from left to right and write down each step");
}

TEST_CASE("question 5") {
    int e = 10 * 1 / 2;
    if (answer5 != e) FAIL_CHECK("question 5: wrong, compare it with question 4: what is calculated first here?");
}

TEST_CASE("question 6") {
    int f = 7.99;
    if (answer6 != f) FAIL_CHECK("question 6: wrong, think about whether C++ rounds or cuts");
}

TEST_CASE("question 7") {
    int g = -17 % 5;
    if (answer7 != g) FAIL_CHECK("question 7: wrong, division cuts towards zero. Which rest is then missing to reach -17?");
}

TEST_CASE("question 8") {
    auto h = 'b' - 'a';
    if (answer8 != h) FAIL_CHECK("question 8: wrong, think about how far apart the two letters are in the alphabet");
}

TEST_CASE("question 9") {
    int i = true + true + false;
    if (answer9 != i) FAIL_CHECK("question 9: wrong, replace the words with the numbers they stand for");
}

TEST_CASE("question 10") {
    auto j = 3;
    j = j + 0.9;
    j = j + 0.9;
    if (answer10 != j) FAIL_CHECK("question 10: wrong, think about which type auto chose, and what fits into it after each line");
}
