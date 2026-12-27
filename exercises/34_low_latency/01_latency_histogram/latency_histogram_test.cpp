#include "latency_histogram.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <vector>

using H = LatencyHistogram;

TEST_CASE("values below 64 have their own bucket") {
    for (std::uint64_t v = 0; v < 64; ++v) {
        CAPTURE(v);
        CHECK(H::bucket_of(v) == v);
        CHECK(H::highest_in(v) == v);
    }
}

TEST_CASE("from 64 on, buckets become wider") {
    CHECK(H::bucket_of(64) == 64);
    CHECK(H::bucket_of(65) == 64);
    CHECK(H::bucket_of(66) == 65);
    CHECK(H::bucket_of(127) == 95);
    CHECK(H::bucket_of(128) == 96);
    CHECK(H::bucket_of(131) == 96);
    CHECK(H::bucket_of(132) == 97);
    CHECK(H::highest_in(64) == 65);
    CHECK(H::highest_in(96) == 131);
}

TEST_CASE("the buckets cover all numbers without holes") {
    std::uint64_t next = 0;
    for (std::size_t b = 0; b < H::bucket_count; ++b) {
        CAPTURE(b);
        REQUIRE_MESSAGE(H::bucket_of(next) == b, "the first value of this bucket is ", next);
        const std::uint64_t highest = H::highest_in(b);
        REQUIRE(highest >= next);
        REQUIRE(H::bucket_of(highest) == b);
        next = highest + 1;
    }
    CHECK_MESSAGE(next == 0, "the last bucket should end at the biggest 64-bit number");
}

TEST_CASE("an empty histogram answers 0") {
    const H h;
    CHECK(h.percentile(50) == 0);
    CHECK(h.count() == 0);
}

TEST_CASE("percentiles of small numbers are exact") {
    H h;
    for (std::uint64_t v = 1; v <= 50; ++v) h.record(v);
    CHECK(h.count() == 50);
    CHECK(h.percentile(50) == 25);
    CHECK(h.percentile(90) == 45);
    CHECK(h.percentile(99) == 50);
    CHECK(h.percentile(100) == 50);
    CHECK_MESSAGE(h.percentile(0.001) == 1, "the answer is at least the smallest value");
}

TEST_CASE("the tail becomes visible") {
    H h;
    for (int i = 0; i < 990; ++i) h.record(1'000);
    for (int i = 0; i < 10; ++i) h.record(1'000'000);
    CHECK(h.percentile(50) <= 1'032);
    CHECK_MESSAGE(h.percentile(99) <= 1'032, "exactly 99% of the values are 1000");
    CHECK_MESSAGE(h.percentile(99.1) == 1'000'000, "never report more than the maximum");
    CHECK(h.max() == 1'000'000);
}

TEST_CASE("the error is at most 1/32, and never makes things look better") {
    std::mt19937_64 rng(1);
    H h;
    std::vector<std::uint64_t> all;
    for (int i = 0; i < 20'000; ++i) {
        const std::uint64_t v = rng() >> (rng() % 60);  // all sizes
        all.push_back(v);
        h.record(v);
    }
    std::sort(all.begin(), all.end());
    for (double p : {1.0, 10.0, 50.0, 75.0, 90.0, 99.0, 100.0}) {
        const auto rank = static_cast<std::size_t>(std::ceil(p * 20'000 / 100.0));
        const std::uint64_t exact = all[rank - 1];
        const std::uint64_t got = h.percentile(p);
        CAPTURE(p);
        CHECK(got >= exact);
        CHECK(got - exact <= exact / 32);
    }
}

TEST_CASE("histograms can be merged") {
    H a, b;
    for (int i = 0; i < 60; ++i) a.record(10);
    for (int i = 0; i < 40; ++i) b.record(5'000);
    a.merge(b);
    CHECK(a.count() == 100);
    CHECK(a.max() == 5'000);
    CHECK(a.percentile(60) == 10);
    CHECK(a.percentile(61) == 5'000);
    b.merge(H{});
    CHECK(b.count() == 40);
}

TEST_CASE("the biggest number is allowed") {
    H h;
    h.record(std::numeric_limits<std::uint64_t>::max());
    CHECK(h.percentile(50) == std::numeric_limits<std::uint64_t>::max());
}
