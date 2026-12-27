#include "float_quiz.hpp"

#include <doctest/doctest.h>

#include <cmath>

// `volatile` makes the program calculate at run time, as in real life.
namespace {
Answer answer(bool b) { return b ? Answer::yes : Answer::no; }
}  // namespace

TEST_CASE("question 1") {
    volatile double a = 0.1, b = 0.2, c = 0.3;
    CHECK_MESSAGE(q1 == answer(a + b == c), "question 1: wrong, can base 2 write 0.1 with a limited number of digits?");
}

TEST_CASE("question 2") {
    volatile double a = 0.5, b = 0.25, c = 0.75;
    CHECK_MESSAGE(q2 == answer(a + b == c), "question 2: wrong, write the three numbers as powers of two");
}

TEST_CASE("question 3") {
    volatile float frames = 16777216.0f;
    frames = frames + 1.0f;
    CHECK_MESSAGE(q3 == static_cast<double>(frames) - 16777216.0,
                  "question 3: wrong, how many digits (in base 2) would the new number need?");
}

TEST_CASE("question 4") {
    int steps = 0;
    for (float x = 1000000.0f; x < 1000001.0f; x = std::nextafter(x, 2000000.0f)) ++steps;
    CHECK_MESSAGE(q4 == steps, "question 4: wrong, between which powers of two is 1000000? A float has 2^23 steps there");
}

TEST_CASE("question 5") {
    volatile double big = 1e20, small = 3.0;
    volatile double inner = -big + small;
    CHECK_MESSAGE(q5 == big + inner, "question 5: wrong, calculate the brackets first, and round");
}

TEST_CASE("question 6") {
    volatile double zero = 0.0;
    volatile double x = zero / zero;
    CHECK_MESSAGE(q6 == answer(x == x), "question 6: wrong, what is x here?");
}

TEST_CASE("question 7") {
    volatile double x = -2.7;
    CHECK_MESSAGE(q7 == static_cast<int>(x), "question 7: wrong, what does the cast do with the digits after the point?");
}

TEST_CASE("question 8") {
    volatile double x = 2.5;
    CHECK_MESSAGE(q8 == std::nearbyint(x), "question 8: wrong, 2.5 is exactly in the middle. Which neighbour is even?");
}
