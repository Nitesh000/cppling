#include "branchless.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <random>
#include <span>
#include <vector>

#include "probe.hpp"

namespace {
std::vector<int> random_numbers(std::size_t n) {
    std::mt19937 random(7);
    std::vector<int> v(n);
    for (int& x : v) x = int(random() % 200);
    return v;
}

std::vector<Probe> probes(const std::vector<int>& values) {
    std::vector<Probe> p;
    for (int v : values) p.push_back({v});
    return p;
}

void reset() { Bit::branches = Probe::comparisons = 0; }
}  // namespace

TEST_CASE("count_below counts") {
    const std::vector<int> v{5, 1, 9, 5, 3};
    CHECK(count_below<int>(v, 5) == 2);
    CHECK(count_below<int>(v, 0) == 0);
    CHECK(count_below<int>(v, 100) == 5);
    CHECK(count_below<int>({}, 100) == 0);
}

TEST_CASE("count_below doesn't decide anything") {
    const auto v = probes(random_numbers(1000));
    reset();
    const auto n = count_below<Probe>(v, Probe{100});
    CHECK_MESSAGE(Bit::branches == 0, Bit::branches << " branches depended on the 1000 values");
    CHECK(n == std::size_t(std::ranges::count_if(random_numbers(1000), [](int x) { return x < 100; })));
}

TEST_CASE("keep_below keeps the order") {
    const std::vector<int> v{5, 1, 9, 5, 3};
    std::vector<int> out(5);
    REQUIRE(keep_below<int>(v, out, 6) == 4);
    out.resize(4);
    CHECK(out == std::vector<int>{5, 1, 5, 3});
    CHECK(keep_below<int>({}, {}, 6) == 0);
    out.assign(5, 0);
    CHECK(keep_below<int>(v, out, 1) == 0);
    REQUIRE(keep_below<int>(v, out, 10) == 5);
    CHECK(out == v);
}

TEST_CASE("keep_below doesn't decide anything") {
    const auto numbers = random_numbers(1000);
    const auto v = probes(numbers);
    std::vector<Probe> out(v.size());
    reset();
    const auto n = keep_below<Probe>(v, out, Probe{100});
    CHECK_MESSAGE(Bit::branches == 0, Bit::branches << " branches depended on the 1000 values");
    std::vector<int> want;
    std::ranges::copy_if(numbers, std::back_inserter(want), [](int x) { return x < 100; });
    REQUIRE(n == want.size());
    for (std::size_t i = 0; i < n; ++i) CHECK(out[i].value == want[i]);
}

TEST_CASE("find_place agrees with std::lower_bound for every length") {
    for (std::size_t n = 0; n <= 40; ++n) {
        std::vector<int> v;
        for (std::size_t i = 0; i < n; ++i) v.push_back(int(i / 3) * 10);  // with equal values
        for (int value = -5; value <= 145; value += 5) {
            CAPTURE(n);
            CAPTURE(value);
            CHECK(find_place<int>(v, value) == std::size_t(std::ranges::lower_bound(v, value) - v.begin()));
        }
    }
}

TEST_CASE("find_place searches without deciding") {
    auto numbers = random_numbers(1000);
    std::ranges::sort(numbers);
    const auto v = probes(numbers);
    for (int value : {-1, 0, 57, 100, 199, 500}) {
        CAPTURE(value);
        reset();
        const auto at = find_place<Probe>(v, Probe{value});
        CHECK_MESSAGE(Bit::branches == 0, Bit::branches << " branches depended on the values");
        CHECK_MESSAGE(Probe::comparisons <= 12, "that took " << Probe::comparisons << " comparisons for 1000 sorted values. Is it still a binary search?");
        CHECK(at == std::size_t(std::ranges::lower_bound(numbers, value) - numbers.begin()));
    }
}
