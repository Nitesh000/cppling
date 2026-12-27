#include "recursion.hpp"

#include <doctest/doctest.h>

TEST_CASE("sum_digits adds up all digits") {
    CHECK(sum_digits(1234) == 10);
    CHECK(sum_digits(90) == 9);
    CHECK(sum_digits(999999999) == 81);
}

TEST_CASE("the sum of a single digit is the digit") {
    CHECK(sum_digits(7) == 7);
    CHECK(sum_digits(0) == 0);
}

TEST_CASE("backwards turns the text around") {
    CHECK(backwards("abc") == "cba");
    CHECK(backwards("stressed") == "desserts");
    CHECK(backwards("ab") == "ba");
}

TEST_CASE("very short texts stay the same") {
    CHECK(backwards("x") == "x");
    CHECK(backwards("") == "");
}

TEST_CASE("power multiplies") {
    CHECK(power(2, 10) == 1024);
    CHECK(power(10, 3) == 1000);
    CHECK(power(-2, 3) == -8);
    CHECK(power(7, 1) == 7);
}

TEST_CASE("anything to the power of 0 is 1") {
    CHECK(power(5, 0) == 1);
    CHECK(power(0, 0) == 1);
}
