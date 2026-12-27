// aabb_tests: Tests for things that bump
//
// A player falls through the floor. A bullet flies through a wall. The cause is
// often one wrong sign or a `<` instead of `<=` in the collision code.
//
// aabb.hpp has three small functions for boxes. Read it, above all the comments:
// they say what should happen in the special cases, and your tests should pin
// that down. A few ideas for geometry:
//
//   - Test all four sides. Code for left and right is often copied and edited, and
//     one of the copies is wrong.
//   - Test what lies exactly ON a border.
//   - Boxes can be next to each other in x and still be apart in y.
//   - Use boxes that are not squares and don't start at 0, so mixed up numbers
//     show.
//
// YOUR TASK: write tests for `contains`, `overlaps` and `push_out`. They must pass
// for the real code and notice every bug that the checker plants. Don't change
// aabb.hpp.
//
// Check it:  ./cppling check aabb_tests
// Stuck?     ./cppling hint aabb_tests

#include "aabb.hpp"

#include <doctest/doctest.h>

TEST_CASE("two boxes at the same place overlap") {
    CHECK(overlaps({0, 0, 10, 10}, {0, 0, 10, 10}));
}

// TODO: more tests
