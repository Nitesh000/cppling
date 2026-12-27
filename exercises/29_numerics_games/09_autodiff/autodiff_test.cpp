#include "autodiff.hpp"

#include <doctest/doctest.h>

#include <cmath>

using doctest::Approx;

TEST_CASE("the basic rules") {
    CHECK(derivative([](auto x) { return x + x; }, 5) == Approx(2));
    CHECK(derivative([](auto x) { return 3 - x; }, 5) == Approx(-1));
    CHECK(derivative([](auto x) { return -x; }, 5) == Approx(-1));
    CHECK(derivative([](auto x) { return x * x; }, 3) == Approx(6));
    CHECK(derivative([](auto x) { return 1 / x; }, 2) == Approx(-0.25));
    CHECK(derivative([](auto x) { return x / 4; }, 2) == Approx(0.25));
}

TEST_CASE("a constant has no slope") {
    CHECK(derivative([](auto) { return Dual(7); }, 1) == 0);
    CHECK(derivative([](auto x) { return x * 0 + 7; }, 1) == 0);
}

TEST_CASE("the values are still right") {
    const Dual y = [](auto x) { return (x * x - 1) / (x + 2) + sqrt(x); }(Dual{4, 1});
    CHECK(y.value == Approx(4.5));
    CHECK(y.slope == Approx((8.0 * 6 - 15) / 36 + 0.25));
}

TEST_CASE("functions inside functions") {
    CHECK(derivative([](auto x) { return sin(x); }, 0) == Approx(1));
    CHECK(derivative([](auto x) { return cos(x); }, 1) == Approx(-std::sin(1.0)));
    CHECK(derivative([](auto x) { return exp(2 * x); }, 0.5) == Approx(2 * std::exp(1.0)));
    CHECK(derivative([](auto x) { return sin(x * x); }, 1.5) == Approx(3 * std::cos(2.25)));
    CHECK(derivative([](auto x) { return sqrt(cos(x)); }, 0.3) ==
          Approx(-std::sin(0.3) / (2 * std::sqrt(std::cos(0.3)))));
}

TEST_CASE("loops and ifs are no problem") {
    const auto power5 = [](auto x) {
        auto result = x;
        for (int i = 0; i < 4; ++i) result = result * x;
        return result;
    };
    CHECK(derivative(power5, 2) == Approx(80));
    const auto absolute = [](auto x) { return x < 0 ? -x : x; };
    CHECK(derivative(absolute, -3) == Approx(-1));
    CHECK(derivative(absolute, 3) == Approx(1));
}

TEST_CASE("the result is exact, not an estimate") {
    CHECK(std::abs(derivative([](auto x) { return exp(x); }, 1) - std::exp(1.0)) < 1e-14);
}

TEST_CASE("Newton's method finds square roots and more") {
    CHECK(find_zero([](auto x) { return x * x - 2; }, 1) == Approx(std::sqrt(2.0)).epsilon(1e-12));
    CHECK(find_zero([](auto x) { return cos(x) - x; }, 1) == Approx(0.7390851332151607).epsilon(1e-12));
    CHECK(find_zero([](auto x) { return exp(x) - 5; }, 0) == Approx(std::log(5.0)).epsilon(1e-12));
}

TEST_CASE("Newton's method gives up if there is no zero") {
    // x*x + 1 never becomes 0. The search must still end.
    (void)find_zero([](auto x) { return x * x + 1; }, 0.7);
}
