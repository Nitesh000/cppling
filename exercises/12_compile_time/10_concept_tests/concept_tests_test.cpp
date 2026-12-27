// concept_tests: Test what must not compile
//
// Constraints are code, and code can be wrong. A constraint that is too strict
// is noticed soon: somebody complains. One that is too loose goes unnoticed
// until a strange type slips through. So the interesting tests are those with
// types that must be refused.
//
// A concept with its arguments is just a bool, so testing it is easy:
//
//     CHECK(std::integral<int>);
//     CHECK_FALSE(std::integral<double>);
//     CHECK((std::same_as<int, int>));      // a comma needs extra parentheses
//
// Good test types break exactly one rule and obey all others. If a type breaks
// two rules at once, the test stays green when one of the rules gets lost.
//
//     struct NoCompare { int id; };         // no ==
//     template <> struct std::hash<NoCompare> { ... };    // but a hash
//
// YOUR TASK: constraints.hpp (in this folder) defines three concepts, and is
// correct. Write tests for all of them. The checker then removes or changes one
// rule after the other, and your tests must notice each time.
//
// Check it:  ./cppling check concept_tests
// Stuck?     ./cppling hint concept_tests

#include "constraints.hpp"

#include <doctest/doctest.h>

#include <string>

TEST_CASE("simple types can be keys") {
    CHECK(Key<int>);
    CHECK(Key<std::string>);
}

// TODO: more tests, for Key, Filter and Packet
