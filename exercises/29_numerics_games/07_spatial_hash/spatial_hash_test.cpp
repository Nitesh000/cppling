#include "spatial_hash.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

namespace {
std::vector<Circle> random_circles(int count, double world, double min_radius, double max_radius) {
    std::mt19937 rng(42);
    // Written by hand, because std::uniform_real_distribution may give other
    // numbers on another system.
    const auto number = [&](double low, double high) { return low + (high - low) * (rng() / 4294967296.0); };
    std::vector<Circle> circles;
    for (int i = 0; i < count; ++i) {
        const double x = number(-world, world);
        const double y = number(-world, world);
        circles.push_back({x, y, number(min_radius, max_radius)});
    }
    return circles;
}

std::vector<Pair> compare_all(const std::vector<Circle>& circles) {
    std::vector<Pair> result;
    for (std::size_t i = 0; i < circles.size(); ++i)
        for (std::size_t j = i + 1; j < circles.size(); ++j)
            if (touches(circles[i], circles[j])) result.emplace_back(i, j);
    return result;
}
}  // namespace

TEST_CASE("nothing touches in an empty world") {
    CHECK(find_touching({}).empty());
    CHECK(find_touching({{0, 0, 1}}).empty());
}

TEST_CASE("circles that touch are found once, sorted") {
    const std::vector<Circle> circles{{0, 0, 1}, {10, 0, 1}, {1.5, 0, 1}, {10, 1, 1}, {0, 1, 1}};
    CHECK((find_touching(circles) == std::vector<Pair>{{0, 2}, {0, 4}, {1, 3}, {2, 4}}));
}

TEST_CASE("the zero point is a place like any other") {
    CHECK((find_touching({{-0.9, -0.9, 1}, {0.9, 0.9, 1}}) == std::vector<Pair>{}));
    CHECK((find_touching({{-0.6, -0.6, 1}, {0.6, 0.6, 1}}) == std::vector<Pair>{{0, 1}}));
    CHECK((find_touching({{-2.5, 0, 1}, {-0.6, 0, 1}, {1.3, 0, 1}}) == std::vector<Pair>{{0, 1}, {1, 2}}));
}

TEST_CASE("different sizes work together") {
    CHECK((find_touching({{0, 0, 5}, {5.5, 0, 0.5}, {-5.5, 0, 0.4}}) == std::vector<Pair>{{0, 1}}));
}

TEST_CASE("points without a size are allowed") {
    CHECK((find_touching({{3, 3, 0}, {3, 3, 0}, {4, 3, 0}}) == std::vector<Pair>{{0, 1}}));
}

TEST_CASE("the result is the same as comparing everything") {
    const auto circles = random_circles(1000, 40, 0.1, 1.5);
    const auto expected = compare_all(circles);
    const auto found = find_touching(circles);
    CHECK(found.size() == expected.size());
    CHECK((found == expected));
}

TEST_CASE("5000 circles need few checks") {
    const auto circles = random_circles(5000, 200, 0.5, 1);
    touch_checks = 0;
    find_touching(circles);
    const long used = touch_checks;
    CHECK_MESSAGE(used < 100'000, "touches() was called ", used, " times. Most of these circles are far apart");
}
