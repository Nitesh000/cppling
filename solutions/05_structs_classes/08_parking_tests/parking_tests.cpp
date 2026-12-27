// parking_tests: solution

#include "parking.hpp"

#include <doctest/doctest.h>

// Each test checks one promise and says it in its name. When it fails, the name
// alone already tells what is broken.

TEST_CASE("a car can enter an empty garage") {
    Garage garage{3};
    CHECK(garage.enter("ADA-1"));
    CHECK(garage.is_inside("ADA-1"));
    CHECK_FALSE(garage.is_inside("BOB-2"));
}

TEST_CASE("the free places are counted") {
    Garage garage{3};
    CHECK(garage.free_places() == 3);
    garage.enter("ADA-1");
    CHECK(garage.free_places() == 2);
    garage.leave("ADA-1");
    CHECK(garage.free_places() == 3);
}

// The edge: the last place can be used, and after that the garage is full. Both
// sides are needed. Bugs with < and <= hide exactly here.
TEST_CASE("the garage fills up to the last place, and no further") {
    Garage garage{2};
    CHECK(garage.enter("ADA-1"));
    CHECK(garage.enter("BOB-2"));
    CHECK_FALSE(garage.enter("EVE-3"));
    CHECK_FALSE(garage.is_inside("EVE-3"));
    CHECK(garage.free_places() == 0);
}

TEST_CASE("the same car can't enter twice") {
    Garage garage{3};
    garage.enter("ADA-1");
    CHECK_FALSE(garage.enter("ADA-1"));
    CHECK(garage.free_places() == 2);  // the refusal changed nothing
}

// With only one car inside, a leave() that always removes the first car would
// look correct. So the test has two and lets the second one go.
TEST_CASE("exactly the car that leaves is gone") {
    Garage garage{3};
    garage.enter("ADA-1");
    garage.enter("BOB-2");
    CHECK(garage.leave("BOB-2"));
    CHECK(garage.is_inside("ADA-1"));
    CHECK_FALSE(garage.is_inside("BOB-2"));
}

TEST_CASE("a car that isn't inside can't leave") {
    Garage garage{3};
    garage.enter("ADA-1");
    CHECK_FALSE(garage.leave("BOB-2"));
    CHECK(garage.is_inside("ADA-1"));
}

TEST_CASE("a place can be used again") {
    Garage garage{1};
    garage.enter("ADA-1");
    garage.leave("ADA-1");
    CHECK(garage.enter("BOB-2"));
}
