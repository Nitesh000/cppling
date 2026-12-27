// unhappy_paths: Test the unhappy path
//
// Most bugs live where things go wrong, because that code runs so rarely.
// Tests are the best place to make it run. doctest has checks for exceptions:
//
//     CHECK_THROWS(open("x"));                              // throws anything
//     CHECK_THROWS_AS(open("x"), std::runtime_error);       // throws this type
//     CHECK_THROWS_WITH(open("x"), "no such file");         // with this message
//     CHECK_NOTHROW(open("notes.txt"));                     // doesn't throw
//
// Prefer CHECK_THROWS_AS: with CHECK_THROWS, a test stays green when the code
// throws for a completely different reason. And don't forget to look at the
// object afterwards. Did a failed call really change nothing?
//
// YOUR TASK: volume.hpp (in this folder) is correct. Write tests for
// parse_percent and Volume that prove it. The checker then plants bugs in
// volume.hpp, one after the other, and your tests must catch every one.
// Think about borders (what is the largest value that is allowed?), empty text,
// text that is almost right, and the state after an error.
//
// Check it:  ./cppling check unhappy_paths
// Stuck?     ./cppling hint unhappy_paths

#include "volume.hpp"

#include <doctest/doctest.h>

#include <stdexcept>

TEST_CASE("a normal percentage is read") {
    CHECK(parse_percent("50") == 50);
}

// TODO: more tests
