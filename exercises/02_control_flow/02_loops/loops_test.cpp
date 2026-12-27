#include "loops.hpp"

#include <doctest/doctest.h>

#include <string>

TEST_CASE("sum_to adds up everything from 1 to n") {
    CHECK_MESSAGE(sum_to(4) == 10, "1 + 2 + 3 + 4 is 10");
    CHECK_MESSAGE(sum_to(1) == 1, "with n = 1 there is only the 1");
    CHECK_MESSAGE(sum_to(100) == 5050, "the famous sum from 1 to 100 is 5050");
}

TEST_CASE("sum_to has nothing to add below 1") {
    CHECK(sum_to(0) == 0);
    CHECK(sum_to(-5) == 0);
}

TEST_CASE("count_digits counts the digits") {
    CHECK(count_digits(7) == 1);
    CHECK(count_digits(10) == 2);
    CHECK(count_digits(1234) == 4);
    CHECK(count_digits(2000000000) == 10);
}

TEST_CASE("count_digits knows that 0 has one digit") { CHECK(count_digits(0) == 1); }

TEST_CASE("fizzbuzz replaces the multiples of 3 and 5") {
    CHECK(fizzbuzz(1) == "1");
    CHECK(fizzbuzz(6) == "1 2 Fizz 4 Buzz Fizz");
}

TEST_CASE("fizzbuzz says FizzBuzz when a number can be divided by both") {
    CHECK(fizzbuzz(16) == "1 2 Fizz 4 Buzz Fizz 7 8 Fizz Buzz 11 Fizz 13 14 FizzBuzz 16");
}

TEST_CASE("fizzbuzz up to 0 is empty") { CHECK(fizzbuzz(0) == ""); }

TEST_CASE("the triangle gets one star wider in each line") {
    CHECK(triangle(1) == "*\n");
    CHECK(triangle(3) == "*\n**\n***\n");
    CHECK(triangle(5) == "*\n**\n***\n****\n*****\n");
}

TEST_CASE("a triangle without height is empty") { CHECK(triangle(0) == ""); }
