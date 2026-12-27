// legacy_characterization: What does it do today?
//
// You have to change a function that nobody understands, and it has no tests. If
// you just start, you will break something, and you won't notice.
//
// First write CHARACTERISATION TESTS. They don't say what the code SHOULD do, but
// what it DOES, including the strange parts: somebody may depend on them. How?
//   1. write a test with a value that is surely wrong:   CHECK(f(3) == -1);
//   2. run it, and read the real value in the failure
//   3. write that value into the test
// Together the tests are a net. With it you can clean up without fear.
//
// The net needs small holes. Look at every `if` in the code, and test both sides
// right at the edge: for `x < 10` that is 9 and 10. Also combine rules, because
// their order can matter.
//
// YOUR TASK: read legacy_fare.hpp and write tests for `fare`. They must pass for
// the real code. Then cppling plants bugs into it, one after the other: typical
// accidents of a clean-up. Your tests must catch every one. Several CHECKs in a
// table are fine. Don't change legacy_fare.hpp.
//
// Check it:  ./cppling check legacy_characterization
// Stuck?     ./cppling hint legacy_characterization

#include "legacy_fare.hpp"

#include <doctest/doctest.h>

TEST_CASE("an adult pays 2.00 for one zone at noon") {
    CHECK(fare(30, 1, 720, "") == 200);
}

// TODO: more tests
