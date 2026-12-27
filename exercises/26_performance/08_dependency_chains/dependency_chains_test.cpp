#include "dependency_chains.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <vector>

#include "traced.hpp"

namespace {
// Different powers and signs, so that a forgotten or doubled element changes the result.
template <class T>
std::vector<T> numbers(std::size_t n, int seed) {
    std::vector<T> v;
    for (std::size_t i = 0; i < n; ++i) v.push_back(T(double((i * 7919 + std::size_t(seed)) % 1009) - 300));
    return v;
}
}  // namespace

TEST_CASE("sum is right for every length") {
    for (std::size_t n = 0; n <= 50; ++n) {
        const auto v = numbers<double>(n, 1);
        double want = 0;
        for (double x : v) want += x;
        CAPTURE(n);
        CHECK(sum<double>(v) == want);  // whole numbers, so nothing is rounded
    }
}

TEST_CASE("dot is right for every length") {
    for (std::size_t n = 0; n <= 50; ++n) {
        const auto a = numbers<double>(n, 1), b = numbers<double>(n, 500);
        double want = 0;
        for (std::size_t i = 0; i < n; ++i) want += a[i] * b[i];
        CAPTURE(n);
        CHECK(dot<double>(a, b) == want);
    }
}

TEST_CASE("it works for floats and ints, too") {
    CHECK(sum<float>(std::vector<float>(100, 0.5f)) == 50.0f);
    CHECK(dot<int>(std::vector<int>(9, 2), std::vector<int>(9, 3)) == 54);
}

TEST_CASE("sum has no long chain") {
    const auto v = numbers<Traced>(1024, 1);
    Traced::operations = 0;
    const auto s = sum<Traced>(v);
    CHECK_MESSAGE(s.depth <= 1024 / 7, "the longest chain has " << s.depth << " steps for 1024 numbers");
    CHECK_MESSAGE(Traced::operations <= 1024 + 32, "that took " << Traced::operations << " operations for 1024 numbers");
}

TEST_CASE("dot has no long chain") {
    const auto a = numbers<Traced>(1024, 1), b = numbers<Traced>(1024, 2);
    Traced::operations = 0;
    const auto s = dot<Traced>(a, b);
    CHECK_MESSAGE(s.depth <= 1024 / 7, "the longest chain has " << s.depth << " steps for 1024 pairs");
    CHECK_MESSAGE(Traced::operations <= 2 * 1024 + 32, "that took " << Traced::operations << " operations for 1024 pairs");
}
