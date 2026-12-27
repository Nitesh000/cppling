// leap_year: Your turn to test
//
// So far the tests checked you. Now you write them. A test calls a function and
// says what should come out:
//
//     TEST_CASE("the bigger of two numbers wins") {
//         CHECK(bigger(3, 8) == 8);
//         CHECK_FALSE(is_odd(4));      // for something that should be false
//     }
//
// Good tests visit every path through the code. For each `if` you need a value
// that goes in and one that doesn't. Values close to a border find the most bugs.
//
// YOUR TASK: read leap_year.hpp. It is correct, so leave it alone. Add tests
// for both functions here. The checker first runs them on the correct code.
// Then it plants 6 bugs, one at a time, and your tests must fail for each of
// them. You may add as many test cases as you like.
//
// Check it:  ./cppling check leap_year
// Stuck?     ./cppling hint leap_year

#include "leap_year.hpp"

#include <doctest/doctest.h>

TEST_CASE("a year that can't be divided by 4 is a normal year") {
    CHECK_FALSE(is_leap_year(2023));
}

// TODO: more tests
