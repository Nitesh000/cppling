#include "reference_quiz.hpp"

#include <doctest/doctest.h>

#include <vector>

// Every test runs the code from the question and compares.

namespace {

void change(int* p) {
    *p = 4;
    p = nullptr;
    (void)p;
}

void grow(int n) {
    n = n * 10;
    (void)n;
}

}  // namespace

TEST_CASE("question 1: a pointer gets a new target") {
    int a = 1, b = 2;
    int* p = &a;
    p = &b;
    *p = 9;
    const bool right = answer1 == a;
    CHECK_MESSAGE(right, "question 1: not yet. Where does p lead when the 9 is written?");
}

TEST_CASE("question 2: assigning to a reference") {
    int a = 1, b = 2;
    int& r = a;
    r = b;
    b = 5;
    const bool right = answer2 == a;
    CHECK_MESSAGE(right, "question 2: not yet. Can r ever become a name for b? What does `r = b` do instead?");
}

TEST_CASE("question 3: two pointers to one variable") {
    int a = 1;
    int* p = &a;
    int* q = p;
    *q = 7;
    *p = *p + 1;
    const bool right = answer3 == a;
    CHECK_MESSAGE(right, "question 3: not yet. `q = p` copies the address, not the variable.");
}

TEST_CASE("question 4: a function changes its pointer") {
    int a = 1;
    change(&a);
    const bool right = answer4 == a;
    CHECK_MESSAGE(right, "question 4: not yet. One line changes the value at the address, the other only the function's own copy of the address.");
}

TEST_CASE("question 5: passing *p") {
    int a = 3;
    int* p = &a;
    grow(*p);
    const bool right = answer5 == a;
    CHECK_MESSAGE(right, "question 5: not yet. Look at the parameter of grow: does it get an address, or a copy of a number?");
}

TEST_CASE("question 6: walking through a vector") {
    std::vector<int> v{10, 20, 30};
    int* p = &v[0];
    *p = *p + 1;
    p = p + 1;
    *p = 5;
    const bool right = answer6 == v[1];
    CHECK_MESSAGE(right, "question 6: not yet. Which element does p lead to when the 5 is written?");
}

TEST_CASE("question 7: a pointer to a pointer") {
    int a = 1, b = 2;
    int* p = &a;
    int** pp = &p;
    *pp = &b;
    *p = 10;
    const bool right = answer7 == a + b;
    CHECK_MESSAGE(right, "question 7: not yet. *pp is another name for p. Where does p lead after that line?");
}
