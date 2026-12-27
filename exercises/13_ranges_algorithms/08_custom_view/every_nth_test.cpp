#include "every_nth.hpp"

#include <doctest/doctest.h>

#include <forward_list>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
std::string text(auto&& range) {
    std::string out;
    int steps = 0;
    for (int n : range) {
        if (++steps > 100) return out + " ... (this loop never ends)";
        out += (out.empty() ? "" : " ") + std::to_string(n);
    }
    return out;
}
}  // namespace

TEST_CASE("every third element") {
    std::vector<int> v{0, 1, 2, 3, 4, 5, 6, 7};
    CHECK(text(v | every_nth(3)) == "0 3 6");
}

TEST_CASE("the last step may end before, on or behind the end") {
    std::vector<int> v{0, 1, 2, 3, 4, 5};
    CHECK(text(v | every_nth(1)) == "0 1 2 3 4 5");
    CHECK(text(v | every_nth(2)) == "0 2 4");
    CHECK(text(v | every_nth(4)) == "0 4");
    CHECK(text(v | every_nth(5)) == "0 5");
    CHECK(text(v | every_nth(6)) == "0");
    CHECK(text(v | every_nth(1'000'000)) == "0");
}

TEST_CASE("an empty range stays empty") {
    std::vector<int> v;
    CHECK(text(v | every_nth(3)) == "");
    CHECK((v | every_nth(3)).empty());
}

TEST_CASE("steps below one are refused") {
    std::vector<int> v{1, 2, 3};
    CHECK_THROWS_AS(v | every_nth(0), std::invalid_argument);
    CHECK_THROWS_AS(v | every_nth(-2), std::invalid_argument);
}

TEST_CASE("the view shows the original elements, not copies") {
    std::vector<int> v{1, 1, 1, 1, 1};
    int steps = 0;
    for (int& n : v | every_nth(2)) {
        if (++steps > 10) break;
        n = 9;
    }
    CHECK(text(v) == "9 1 9 1 9");
}

TEST_CASE("it works on a list, which can only step forward") {
    std::forward_list<int> list{10, 11, 12, 13, 14};
    CHECK(text(list | every_nth(2)) == "10 12 14");
}

TEST_CASE("it fits between other views") {
    std::vector<int> v{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    auto even = std::views::filter([](int n) { return n % 2 == 0; });
    auto negative = std::views::transform([](int n) { return -n; });
    CHECK(text(v | even | every_nth(2) | negative) == "-2 -6 -10");
    CHECK(text(v | every_nth(2) | every_nth(2)) == "1 5 9");
}

TEST_CASE("it is lazy, so an endless range is no problem") {
    CHECK(text(std::views::iota(0) | every_nth(100) | std::views::take(4)) == "0 100 200 300");
}

TEST_CASE("the concepts agree that it is a view") {
    using View = EveryNthView<std::views::all_t<std::vector<int>&>>;
    CHECK(std::ranges::view<View>);
    CHECK(std::ranges::forward_range<View>);
}
