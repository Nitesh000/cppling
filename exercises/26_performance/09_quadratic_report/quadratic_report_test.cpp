#include "quadratic_report.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <vector>

#include "num.hpp"

namespace {
std::vector<Num> nums(std::vector<long> values) {
    std::vector<Num> r;
    for (long v : values) r.push_back({v});
    return r;
}

std::vector<Num> shuffled(long n) {  // 0 to n-1, each once; n must not be a multiple of 7919
    std::vector<Num> r;
    for (long i = 0; i < n; ++i) r.push_back({i * 7919 % n});
    return r;
}

std::vector<long> plain(const std::vector<Num>& values) {
    std::vector<long> r;
    for (Num n : values) r.push_back(n.value);
    return r;
}

template <class F>
long steps_of(F&& code) {
    Num::steps = 0;
    code();
    return Num::steps;
}
}  // namespace

TEST_CASE("has_duplicate finds equal values anywhere") {
    CHECK_FALSE(has_duplicate({}));
    CHECK_FALSE(has_duplicate(nums({1})));
    CHECK_FALSE(has_duplicate(nums({1, 2, 3, -1})));
    CHECK(has_duplicate(nums({1, 2, 3, 1})));
    CHECK(has_duplicate(nums({5, 5})));
    CHECK(has_duplicate(nums({0, -7, 3, -7, 9})));
}

TEST_CASE("has_duplicate copes with 4000 values") {
    const auto values = shuffled(4000);
    bool found = true;
    const long steps = steps_of([&] { found = has_duplicate(values); });
    CHECK_FALSE(found);
    CHECK_MESSAGE(steps <= 4000 * 40, "that took " << steps << " steps for 4000 values");
}

TEST_CASE("window_sums adds up each window") {
    CHECK(plain(window_sums(nums({1, 2, 3, 4}), 2)) == std::vector<long>{3, 5, 7});
    CHECK(plain(window_sums(nums({1, 2, 3, 4}), 1)) == std::vector<long>{1, 2, 3, 4});
    CHECK(plain(window_sums(nums({1, -2, 3, 4}), 4)) == std::vector<long>{6});
    CHECK(window_sums(nums({1, 2, 3, 4}), 5).empty());
    CHECK(window_sums({}, 1).empty());
}

TEST_CASE("window_sums doesn't care how long the window is") {
    const auto values = shuffled(4000);
    for (std::size_t length : {2, 100, 2000}) {
        CAPTURE(length);
        std::vector<Num> sums;
        const long steps = steps_of([&] { sums = window_sums(values, length); });
        REQUIRE(sums.size() == 4001 - length);
        long last = 0;
        for (std::size_t i = 4000 - length; i < 4000; ++i) last += values[i].value;
        CHECK(sums.back().value == last);
        CHECK_MESSAGE(steps <= 4000 * 3, "that took " << steps << " steps for 4000 values");
    }
}

TEST_CASE("count_in_ranges includes both ends") {
    const auto values = nums({10, 40, 20, 20, 30});
    const auto counts = count_in_ranges(values, {{{20}, {30}}, {{0}, {9}}, {{0}, {100}}, {{41}, {99}}, {{20}, {20}}, {{40}, {40}}, {{11}, {19}}});
    CHECK(counts == std::vector<std::size_t>{3, 0, 5, 0, 2, 1, 0});
    CHECK(count_in_ranges({}, {{{1}, {2}}}) == std::vector<std::size_t>{0});
    CHECK(count_in_ranges(values, {}).empty());
}

TEST_CASE("a range that is upside down contains nothing") {
    CHECK(count_in_ranges(nums({10, 20, 30, 40}), {{{35}, {15}}, {{20}, {10}}}) == std::vector<std::size_t>{0, 0});
}

TEST_CASE("count_in_ranges copes with 4000 values and 4000 ranges") {
    const auto values = shuffled(4000);
    std::vector<Range> ranges;
    for (long i = 0; i < 4000; ++i) ranges.push_back({{i / 2}, {i}});
    std::vector<std::size_t> counts;
    const long steps = steps_of([&] { counts = count_in_ranges(values, ranges); });
    REQUIRE(counts.size() == 4000);
    CHECK(counts[100] == 51);
    CHECK(counts[3999] == 2001);
    CHECK_MESSAGE(steps <= 8000 * 40, "that took " << steps << " steps for 4000 values and 4000 ranges");
}
