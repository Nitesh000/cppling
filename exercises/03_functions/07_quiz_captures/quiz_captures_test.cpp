#include "quiz_captures.hpp"

#include <doctest/doctest.h>

static int puzzle1() {
    int x{1};
    auto f = [x] { return x; };
    x = 5;
    return f();
}

static int puzzle2() {
    int x{1};
    auto f = [&x] { return x; };
    x = 5;
    return f();
}

static int puzzle3() {
    int x{10};
    auto f = [&x](int n) { x += n; };
    f(1);
    f(2);
    return x;
}

static int puzzle4() {
    int x{10};
    auto f = [x](int n) mutable { x += n; return x; };
    f(1);
    f(2);
    return x;
}

static int puzzle5() {
    int x{10};
    auto f = [x](int n) mutable { x += n; return x; };
    f(1);
    return f(2);
}

static int puzzle6() {
    int x{0};
    auto count = [x]() mutable { return ++x; };
    count();
    count();
    auto other = count;
    count();
    return other();
}

static int puzzle7() {
    int a{1};
    int b{1};
    auto f = [a, &b] { return a * 10 + b; };
    a = 7;
    b = 7;
    return f();
}

TEST_CASE("question 1") {
    if (answer1 != puzzle1()) FAIL_CHECK("question 1: wrong, think about when the copy is made");
}

TEST_CASE("question 2") {
    if (answer2 != puzzle2()) FAIL_CHECK("question 2: wrong, think about what changes with the &");
}

TEST_CASE("question 3") {
    if (answer3 != puzzle3()) FAIL_CHECK("question 3: wrong, think about which x the lambda adds to");
}

TEST_CASE("question 4") {
    if (answer4 != puzzle4()) FAIL_CHECK("question 4: wrong, think about whose x is returned in the last line");
}

TEST_CASE("question 5") {
    if (answer5 != puzzle5()) FAIL_CHECK("question 5: wrong, think about what the lambda remembers from the first call");
}

TEST_CASE("question 6") {
    if (answer6 != puzzle6()) FAIL_CHECK("question 6: wrong, think about how far `count` had got when it was copied, and whether the two share anything");
}

TEST_CASE("question 7") {
    if (answer7 != puzzle7()) FAIL_CHECK("question 7: wrong, treat a and b separately: one is a copy, one is the original");
}
