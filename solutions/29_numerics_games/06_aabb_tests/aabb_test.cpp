// aabb_tests: solution

#include "aabb.hpp"

#include <doctest/doctest.h>

// Not a square, and not at 0, 0. Its corners are (10, 20) and (40, 30).
const Box box{10, 20, 30, 10};

TEST_CASE("a point in the middle is inside, points on each side are not") {
    CHECK(contains(box, {25, 25}));
    CHECK_FALSE(contains(box, {5, 25}));
    CHECK_FALSE(contains(box, {45, 25}));
    CHECK_FALSE(contains(box, {25, 15}));
    CHECK_FALSE(contains(box, {25, 35}));
}

TEST_CASE("the left and top edges belong to the box, right and bottom don't") {
    CHECK(contains(box, {10, 25}));
    CHECK(contains(box, {25, 20}));
    CHECK_FALSE(contains(box, {40, 25}));
    CHECK_FALSE(contains(box, {25, 30}));
}

// For each side: just touching, and one unit deeper. The pair pins down the border.
TEST_CASE("touching is not overlapping") {
    CHECK_FALSE(overlaps({0, 20, 10, 10}, box));
    CHECK(overlaps({0, 20, 11, 10}, box));
    CHECK_FALSE(overlaps({40, 20, 10, 10}, box));
    CHECK(overlaps({39, 20, 10, 10}, box));
    CHECK_FALSE(overlaps({10, 10, 30, 10}, box));
    CHECK(overlaps({10, 10, 30, 11}, box));
    CHECK_FALSE(overlaps({10, 30, 30, 10}, box));
    CHECK(overlaps({10, 29, 30, 10}, box));
}

TEST_CASE("boxes far away on one axis don't overlap") {
    CHECK_FALSE(overlaps({15, 100, 5, 5}, box));
    CHECK_FALSE(overlaps({100, 22, 5, 5}, box));
}

TEST_CASE("nothing to push if nothing overlaps") {
    CHECK_FALSE(push_out({40, 20, 10, 10}, box).has_value());
}

// One case for each direction: 1 unit deep there, more in all the others.
TEST_CASE("a box is pushed out on the nearest side") {
    CHECK(push_out({6, 22, 5, 5}, box) == Vec2{-1, 0});
    CHECK(push_out({39, 22, 5, 5}, box) == Vec2{1, 0});
    CHECK(push_out({20, 16, 5, 5}, box) == Vec2{0, -1});
    CHECK(push_out({20, 29, 5, 5}, box) == Vec2{0, 1});
}

TEST_CASE("on a tie the box moves along x") {
    CHECK(push_out({8, 18, 4, 4}, box) == Vec2{-2, 0});
}

// A property: it says something about every result, whatever the numbers are.
TEST_CASE("after the push the boxes only touch") {
    for (double x = 5; x < 45; x += 2.5) {
        for (double y = 15; y < 35; y += 2.5) {
            Box a{x, y, 6, 6};
            const auto way = push_out(a, box);
            if (!way) continue;
            CAPTURE(x);
            CAPTURE(y);
            a.left += way->x;
            a.top += way->y;
            CHECK_FALSE(overlaps(a, box));
        }
    }
}
