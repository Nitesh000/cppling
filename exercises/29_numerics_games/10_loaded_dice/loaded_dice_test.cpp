#include "loaded_dice.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace {
// A "generator" that returns prepared numbers.
struct Fixed {
    std::vector<std::uint32_t> numbers;
    std::size_t next = 0;
    std::uint32_t operator()() { return numbers[next++ % numbers.size()]; }
};
}  // namespace

TEST_CASE("the generator can be repeated") {
    Pcg32 a(42), b(42), c(43);
    const auto x = a();
    CHECK(x == b());
    CHECK(x != c());
}

TEST_CASE("a dice shows 1 to 6 equally often") {
    Pcg32 rng(1);
    std::array<int, 6> count{};
    for (int i = 0; i < 60'000; ++i) {
        const auto side = below(rng, 6);
        REQUIRE(side < 6);
        ++count[side];
    }
    for (int c : count) CHECK((c > 9500 && c < 10'500));
}

TEST_CASE("a very big dice is fair too") {
    Pcg32 rng(2);
    const std::uint32_t n = 3'000'000'000;
    int low = 0;
    for (int i = 0; i < 100'000; ++i)
        if (below(rng, n) < 1'000'000'000) ++low;
    CHECK_MESSAGE((low > 32'300 && low < 34'300), "the lowest third came up ", low,
                  " times in 100000 throws, but about 33333 would be fair. Can 2^32 results be shared evenly by n?");
}

TEST_CASE("below also works for 1 and for powers of two") {
    Pcg32 rng(3);
    for (int i = 0; i < 100; ++i) {
        CHECK(below(rng, 1) == 0);
        CHECK(below(rng, 0x80000000u) < 0x80000000u);
    }
}

TEST_CASE("unit never reaches 1") {
    Fixed highest{{0xFFFFFFFF}};
    CHECK_MESSAGE(unit(highest) < 1.0f, "for the biggest random number, unit() is 1");
    Fixed almost{{0xFFFFFF80}};
    CHECK(unit(almost) < 1.0f);
    Fixed lowest{{0}};
    CHECK(unit(lowest) == 0.0f);
}

TEST_CASE("unit is spread evenly") {
    Pcg32 rng(4);
    double sum = 0;
    int first_tenth = 0;
    for (int i = 0; i < 100'000; ++i) {
        const float u = unit(rng);
        sum += u;
        if (u < 0.1f) ++first_tenth;
    }
    CHECK(sum / 100'000 == doctest::Approx(0.5).epsilon(0.02));
    CHECK((first_tenth > 9500 && first_tenth < 10'500));
}

TEST_CASE("each order of three cards has the same chance") {
    Pcg32 rng(5);
    std::map<std::string, int> count;
    for (int i = 0; i < 60'000; ++i) {
        std::string cards = "ABC";
        shuffle(std::span<char>(cards), rng);
        ++count[cards];
    }
    CHECK(count.size() == 6);
    for (const auto& [order, times] : count)
        CHECK_MESSAGE((times > 9500 && times < 10'500), "the order ", order, " came up ", times,
                      " times in 60000 shuffles, but about 10000 would be fair");
}

TEST_CASE("a shuffle keeps all elements") {
    Pcg32 rng(6);
    std::vector<int> v{1, 2, 3, 4, 5, 6, 7, 8};
    shuffle(std::span<int>(v), rng);
    std::sort(v.begin(), v.end());
    CHECK(v == std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8});
    std::vector<int> empty;
    shuffle(std::span<int>(empty), rng);
    CHECK(empty.empty());
}

TEST_CASE("prizes come up as often as their weight says") {
    Pcg32 rng(7);
    const std::vector<std::uint32_t> weights{0, 1, 3, 0, 6, 0};
    std::array<int, 6> count{};
    for (int i = 0; i < 100'000; ++i) ++count[pick_weighted(rng, weights)];
    CHECK_MESSAGE(count[0] == 0, "a weight of 0 must never win");
    CHECK(count[3] == 0);
    CHECK(count[5] == 0);
    CHECK_MESSAGE((count[1] > 9500 && count[1] < 10'500), "index 1 won ", count[1], " times, but should win about 10000");
    CHECK((count[2] > 29'300 && count[2] < 30'700));
    CHECK((count[4] > 59'300 && count[4] < 60'700));
}
