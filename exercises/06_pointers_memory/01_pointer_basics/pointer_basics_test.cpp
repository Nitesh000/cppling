#include "pointer_basics.hpp"

#include <doctest/doctest.h>

TEST_CASE("swap_values exchanges the values of two variables") {
    int left = 1;
    int right = 2;
    swap_values(&left, &right);
    CHECK(left == 2);
    CHECK(right == 1);
}

TEST_CASE("swapping a variable with itself changes nothing") {
    int only = 7;
    swap_values(&only, &only);
    CHECK(only == 7);
}

TEST_CASE("larger tells which variable has the larger value") {
    int small = 3;
    int big = 9;
    CHECK_MESSAGE(larger(&small, &big) == &big, "expected the address of the variable with 9");
    CHECK_MESSAGE(larger(&big, &small) == &big, "expected the address of the variable with 9");
}

TEST_CASE("larger prefers the first of two equal values") {
    int a = 4;
    int b = 4;
    CHECK_MESSAGE(larger(&a, &b) == &a, "expected the address of the first variable");
}

TEST_CASE("the caller can change the larger variable through the result") {
    int small = 3;
    int big = 9;
    *larger(&small, &big) = 0;
    CHECK(big == 0);
    CHECK(small == 3);
}

TEST_CASE("heal changes the hero of the caller") {
    Hero hero{"Ada", 40};
    heal(&hero, 25);
    CHECK(hero.health == 65);
    CHECK(hero.name == "Ada");
}

TEST_CASE("heal stops at 100") {
    Hero hero{"Bob", 90};
    heal(&hero, 10);
    CHECK(hero.health == 100);
    heal(&hero, 50);
    CHECK(hero.health == 100);
}
