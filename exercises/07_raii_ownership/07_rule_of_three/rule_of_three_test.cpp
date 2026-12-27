#include "rule_of_three.hpp"

#include <doctest/doctest.h>

#include <type_traits>
#include <utility>
#include <vector>

TEST_CASE("a grid starts with zeros") {
    Grid g(3, 2);
    CHECK(g.width() == 3);
    CHECK(g.height() == 2);
    CHECK(g.at(2, 1) == 0);
}

// The two grids are deleted by hand here, so a mistake gives a clear message and not a crash.
TEST_CASE("a copy has cells of its own") {
    auto* a = new Grid(2, 2);
    a->at(1, 1) = 7;
    auto* b = new Grid(*a);
    b->at(1, 1) = 99;
    const int original = a->at(1, 1);
    const bool shared = &a->at(0, 0) == &b->at(0, 0);
    if (!shared) {
        delete a;
        CHECK_MESSAGE(b->at(1, 1) == 99, "the copy must stay valid when the original goes");
        delete b;
    }
    REQUIRE_FALSE_MESSAGE(shared, "the copy points to the very same memory as the original");
    CHECK_MESSAGE(original == 7, "writing to the copy changed the original");
}

TEST_CASE("a copy has the same size and content") {
    Grid a(3, 2);
    for (std::size_t y = 0; y < 2; ++y)
        for (std::size_t x = 0; x < 3; ++x) a.at(x, y) = static_cast<int>(10 * y + x);
    const Grid b = a;
    CHECK(b.width() == 3);
    CHECK(b.height() == 2);
    for (std::size_t y = 0; y < 2; ++y)
        for (std::size_t x = 0; x < 3; ++x) {
            CAPTURE(x);
            CAPTURE(y);
            CHECK(b.at(x, y) == static_cast<int>(10 * y + x));
        }
}

TEST_CASE("assignment replaces a grid of another size") {
    Grid small(1, 1);
    small.at(0, 0) = 5;
    Grid big(40, 30);
    big.at(39, 29) = 8;

    Grid g(2, 2);
    g = big;
    CHECK(g.width() == 40);
    CHECK(g.height() == 30);
    CHECK(g.at(39, 29) == 8);
    g.at(0, 0) = 1;
    CHECK_MESSAGE(big.at(0, 0) == 0, "after the assignment the two grids must be independent");

    g = small;
    CHECK(g.width() == 1);
    CHECK(g.height() == 1);
    CHECK(g.at(0, 0) == 5);
}

TEST_CASE("assigning a grid to itself changes nothing") {
    Grid g(2, 1);
    g.at(1, 0) = 42;
    const Grid& same = g;
    g = same;
    CHECK(g.width() == 2);
    CHECK(g.at(1, 0) == 42);
}

TEST_CASE("assignments can be chained") {
    static_assert(std::is_same_v<decltype(std::declval<Grid&>() = std::declval<const Grid&>()), Grid&>,
                  "operator= should return Grid&");
    Grid a(1, 1), b(2, 2), c(3, 3);
    c.at(2, 2) = 3;
    a = b = c;
    CHECK(a.at(2, 2) == 3);
    CHECK(b.at(2, 2) == 3);
}

TEST_CASE("grids can live in a vector") {
    std::vector<Grid> levels;
    for (int i = 0; i < 10; ++i) {
        Grid g(2, 2);
        g.at(0, 0) = i;
        levels.push_back(g);
    }
    for (int i = 0; i < 10; ++i) CHECK(levels[static_cast<std::size_t>(i)].at(0, 0) == i);
}
