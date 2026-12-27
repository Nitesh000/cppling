#include "container_quiz.hpp"

#include <doctest/doctest.h>

#include <vector>

// Every test runs the code from the question and compares.

TEST_CASE("question 1: changing b after b = a") {
    std::vector<int> a{1, 2, 3};
    std::vector<int> b = a;
    b[0] = 99;
    const bool right = answer1 == a[0];
    CHECK_MESSAGE(right, "question 1: not yet. How many lists exist after `b = a`?");
}

TEST_CASE("question 2: changing b when b is a reference") {
    std::vector<int> a{1, 2, 3};
    std::vector<int>& b = a;
    b[0] = 99;
    const bool right = answer2 == a[0];
    CHECK_MESSAGE(right, "question 2: not yet. There is one small `&` more than in question 1. How many lists exist now?");
}

TEST_CASE("question 3: assigning to the loop variable") {
    std::vector<int> a{1, 2, 3};
    for (int n : a) {
        n = 10;
        (void)n;
    }
    int sum = 0;
    for (int n : a) sum += n;
    const bool right = answer3 == sum;
    CHECK_MESSAGE(right, "question 3: not yet. Is `int n` the element itself, or a copy of it?");
}

TEST_CASE("question 4: round brackets") {
    std::vector<int> a(4, 2);
    const bool right = answer4 == static_cast<int>(a.size());
    CHECK_MESSAGE(right, "question 4: not yet. Round brackets mean: (how many, which value).");
}

TEST_CASE("question 5: curly brackets") {
    std::vector<int> a{4, 2};
    const bool right = answer5 == static_cast<int>(a.size());
    CHECK_MESSAGE(right, "question 5: not yet. Curly brackets list the elements one by one.");
}

TEST_CASE("question 6: push_back after giving a size") {
    std::vector<int> a(3);
    a.push_back(7);
    const bool right = answer6 == static_cast<int>(a.size());
    CHECK_MESSAGE(right, "question 6: not yet. Does push_back fill the first free place, or add a new one at the end?");
}

TEST_CASE("question 7: shrinking and growing again") {
    std::vector<int> a{5, 6, 7};
    a.resize(2);
    a.resize(3);
    const bool right = answer7 == a[2];
    CHECK_MESSAGE(right, "question 7: not yet. The first resize destroys the last element. What does a brand-new int in a vector start with?");
}

TEST_CASE("question 8: reserving room") {
    std::vector<int> a;
    a.reserve(100);
    a.push_back(1);
    const bool right = answer8 == static_cast<int>(a.size());
    CHECK_MESSAGE(right, "question 8: not yet. A reserved table in a restaurant has places, but are there guests on them?");
}
