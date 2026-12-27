#include "week_array.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <string>

namespace {

template <std::size_t N>
std::string show(const std::array<int, N>& numbers) {
    std::string text = "[";
    for (int n : numbers) {
        if (text.size() > 1) text += ", ";
        text += std::to_string(n);
    }
    return text + "]";
}

}  // namespace

TEST_CASE("the average of equal days is that temperature") {
    CHECK(average({20, 20, 20, 20, 20, 20, 20}) == doctest::Approx(20.0));
}

TEST_CASE("the average keeps the part after the point") {
    CHECK(average({1, 2, 3, 4, 5, 6, 8}) == doctest::Approx(29.0 / 7.0));
    CHECK(average({-1, 0, 0, 0, 0, 0, 0}) == doctest::Approx(-1.0 / 7.0));
}

TEST_CASE("warmest_day returns a position, not a temperature") {
    CHECK(warmest_day({1, 2, 9, 4, 5, 6, 7}) == 2);
    CHECK(warmest_day({30, 2, 9, 4, 5, 6, 7}) == 0);
    CHECK(warmest_day({1, 2, 3, 4, 5, 6, 7}) == 6);
}

TEST_CASE("warmest_day works in a week of frost") {
    CHECK(warmest_day({-9, -8, -3, -4, -5, -6, -7}) == 2);
}

TEST_CASE("the first of several equally warm days wins") {
    CHECK(warmest_day({1, 8, 3, 8, 8, 0, 0}) == 1);
}

TEST_CASE("changes compares each day with the day before") {
    CHECK(show(changes({10, 12, 11, 11, 15, 5, 6})) == "[2, -1, 0, 4, -10, 1]");
    CHECK(show(changes({3, 3, 3, 3, 3, 3, 3})) == "[0, 0, 0, 0, 0, 0]");
}
