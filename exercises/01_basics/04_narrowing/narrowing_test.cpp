#include "narrowing.hpp"

#include <doctest/doctest.h>

TEST_CASE("the average keeps its fraction") {
    CHECK_MESSAGE(average(1, 2) == doctest::Approx(1.5), "average(1, 2) should be 1.5");
    CHECK_MESSAGE(average(4, 1) == doctest::Approx(2.5), "average(4, 1) should be 2.5");
}

TEST_CASE("the average of equal marks is that mark") {
    CHECK_MESSAGE(average(3, 3) == doctest::Approx(3.0), "average(3, 3) should be 3");
}

TEST_CASE("percentages below 100 are not zero") {
    CHECK_MESSAGE(percent(1, 4) == doctest::Approx(25.0), "percent(1, 4) should be 25");
    CHECK_MESSAGE(percent(1, 8) == doctest::Approx(12.5), "percent(1, 8) should be 12.5");
}

TEST_CASE("percentages can be more than 100") {
    CHECK_MESSAGE(percent(3, 2) == doctest::Approx(150.0), "percent(3, 2) should be 150");
}

TEST_CASE("euros become cents without losing one") {
    CHECK_MESSAGE(to_cents(2.50) == 250, "2.50 euros are 250 cents");
    CHECK_MESSAGE(to_cents(19.99) == 1999, "19.99 euros are 1999 cents: nobody likes to lose a cent");
    CHECK_MESSAGE(to_cents(0.29) == 29, "0.29 euros are 29 cents");
}

TEST_CASE("a debt is rounded correctly too") {
    CHECK_MESSAGE(to_cents(-19.99) == -1999, "-19.99 euros are -1999 cents");
}
