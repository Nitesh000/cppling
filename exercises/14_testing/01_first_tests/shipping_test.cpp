// first_tests: Your first tests
//
// Until now we wrote the tests. Now it is your turn! A test is a small piece of
// code that calls other code and checks the answer. This course uses the library
// doctest:
//
//     TEST_CASE("an adult pays the full price") {       // a sentence, not a function name
//         CHECK(ticket_price(30) == 1200);              // compares, and goes on if wrong
//         CHECK_THROWS_AS(ticket_price(-1), std::invalid_argument);   // must throw this
//     }
//
// How do we check *your* tests? First they must pass on the correct code. Then we
// plant bugs in a copy of shipping.hpp, one at a time, and for every bug at least
// one of your tests has to fail. A test that can't fail is worth nothing.
//
// Most bugs live at borders. If a rule changes at 100, then 99, 100 and 101 are
// much more interesting than 57.
//
// YOUR TASK: read shipping.hpp, which describes the rules. Add checks to this file
// until all planted bugs are caught. Don't change shipping.hpp.
//
// Check it:  ./cppling check first_tests
// Stuck?     ./cppling hint first_tests

#include "shipping.hpp"

#include <doctest/doctest.h>

#include <stdexcept>

TEST_CASE("a small basket pays the full shipping cost") {
    CHECK(shipping_cost(1000) == 499);
}

// TODO: the other rules, and their borders
