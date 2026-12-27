#include "vector_basics.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {

// Turns a list into text such as "[1, 2, 3]", so failures are easy to read.
std::string show(const std::vector<int>& numbers) {
    std::string text = "[";
    for (int n : numbers) {
        if (text.size() > 1) text += ", ";
        text += std::to_string(n);
    }
    return text + "]";
}

}  // namespace

TEST_CASE("evens keeps the even numbers in order") {
    CHECK(show(evens({1, 2, 3, 4, 6})) == "[2, 4, 6]");
    CHECK(show(evens({8, 3, 2})) == "[8, 2]");
}

TEST_CASE("zero and negative numbers can be even too") {
    CHECK(show(evens({-4, -3, 0, 1})) == "[-4, 0]");
}

TEST_CASE("evens of nothing, or of only odd numbers, is an empty list") {
    CHECK(show(evens({})) == "[]");
    CHECK(show(evens({1, 3, 5})) == "[]");
}

TEST_CASE("largest finds the largest number wherever it is") {
    CHECK(largest({3, 9, 4}) == 9);
    CHECK(largest({9, 3, 4}) == 9);
    CHECK(largest({3, 4, 9}) == 9);
    CHECK(largest({5}) == 5);
}

TEST_CASE("largest works when all numbers are negative") {
    CHECK(largest({-7, -2, -5}) == -2);
}

TEST_CASE("largest of an empty list is 0") {
    CHECK(largest({}) == 0);
}

TEST_CASE("last_n returns the end of the list") {
    CHECK(show(last_n({1, 2, 3, 4, 5}, 2)) == "[4, 5]");
    CHECK(show(last_n({1, 2, 3}, 3)) == "[1, 2, 3]");
}

TEST_CASE("last_n with 0 returns nothing") {
    CHECK(show(last_n({1, 2, 3}, 0)) == "[]");
}

TEST_CASE("last_n copes with asking for too many") {
    CHECK(show(last_n({1, 2}, 10)) == "[1, 2]");
    CHECK(show(last_n({}, 3)) == "[]");
}
