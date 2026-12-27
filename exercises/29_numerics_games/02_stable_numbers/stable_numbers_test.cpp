#include "stable_numbers.hpp"

#include <doctest/doctest.h>

#include <vector>

TEST_CASE("sum: simple cases still work") {
    CHECK(sum(std::vector<double>{}) == 0);
    CHECK(sum(std::vector<double>{1, 2, 3.5}) == 6.5);
}

TEST_CASE("sum: small values next to a huge one are not lost") {
    CHECK_MESSAGE(sum(std::vector<double>{1, 1e100, 1, -1e100}) == 2, "both ones count");
    CHECK(sum(std::vector<double>{1e16, 1, 1, -1e16}) == 2);
}

TEST_CASE("sum: ten million small steps") {
    const std::vector<double> steps(10'000'000, 0.1);
    CHECK_MESSAGE(sum(steps) == 1'000'000.0, "tiny errors must not pile up");
}

TEST_CASE("variance: simple cases still work") {
    CHECK(variance(std::vector<double>{4, 7, 13, 16}) == doctest::Approx(30));
    CHECK(variance(std::vector<double>{5, 5, 5}) == doctest::Approx(0));
}

TEST_CASE("variance: moving all values doesn't change it") {
    CHECK_MESSAGE(variance(std::vector<double>{1e9 + 4, 1e9 + 7, 1e9 + 13, 1e9 + 16}) == doctest::Approx(30),
                  "these are the values 4, 7, 13, 16 again, just further away from zero");
}

TEST_CASE("solve_quadratic: simple cases still work") {
    const auto [a, b] = solve_quadratic(-5, 6);
    CHECK(a == doctest::Approx(2));
    CHECK(b == doctest::Approx(3));
    const auto [c, d] = solve_quadratic(1, -6);
    CHECK(c == doctest::Approx(-3));
    CHECK(d == doctest::Approx(2));
}

TEST_CASE("solve_quadratic: a tiny solution next to a big one") {
    const auto [a, b] = solve_quadratic(-1e9, 1);
    CHECK_MESSAGE(a * 1e9 == doctest::Approx(1), "the small solution should be about 1e-9");
    CHECK(b == doctest::Approx(1e9));
    const auto [c, d] = solve_quadratic(1e9, 1);
    CHECK(c == doctest::Approx(-1e9));
    CHECK_MESSAGE(d * 1e9 == doctest::Approx(-1), "the solution near zero should be about -1e-9");
}

TEST_CASE("nearly_equal: rounding errors are forgiven, at every size") {
    CHECK(nearly_equal(0.1 + 0.2, 0.3));
    CHECK_MESSAGE(nearly_equal(1e20 / 3 * 3, 1.0000000000000002e20), "these differ only in the 16th digit");
    CHECK(nearly_equal(-1e15, -1e15 - 0.5));
    CHECK(nearly_equal(0, 1e-15));
}

TEST_CASE("nearly_equal: real differences are noticed, at every size") {
    CHECK_FALSE(nearly_equal(1, 1.001));
    CHECK_FALSE(nearly_equal(1, -1));
    CHECK_FALSE_MESSAGE(nearly_equal(2e-10, 3e-10), "one of these is 50% bigger than the other");
}
