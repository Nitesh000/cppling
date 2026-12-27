// parking_tests: Now you write the tests
//
// Until now, tests checked your code. This time you write them. A test creates
// an object, does something with it and checks the result:
//
//     TEST_CASE("a new lamp is off") {      // a sentence that should be true
//         Lamp lamp;
//         CHECK(lamp.is_on() == false);     // stops nothing, reports a mistake
//     }
//
// Good tests ask what could go wrong: the edges (the last free place), the
// refusals (a full garage), and whether a refusal really changed nothing.
//
// The file parking.hpp contains a class Garage that works. The checker plants
// one bug after the other into a copy of it and runs your tests. A test suite
// is good when every bug makes at least one test fail.
//
// YOUR TASK: read parking.hpp, and add tests to this file until all planted bugs
// are caught. When one survives, the checker tells you which.
//
// Check it:  ./cppling check parking_tests
// Stuck?     ./cppling hint parking_tests

#include "parking.hpp"

#include <doctest/doctest.h>

TEST_CASE("a car can enter an empty garage") {
    Garage garage{3};
    CHECK(garage.enter("ADA-1"));
}

// TODO: more tests
