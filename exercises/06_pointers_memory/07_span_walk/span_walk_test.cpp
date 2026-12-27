#include "span_walk.hpp"

#include <doctest/doctest.h>

#include <array>
#include <span>
#include <string>
#include <vector>

namespace {

std::string show(std::span<const int> numbers) {
    std::string text;
    for (int n : numbers) text += std::to_string(n) + " ";
    return text;
}

}  // namespace

TEST_CASE("sum adds the numbers of a range") {
    const int numbers[] = {1, 2, 3, 4};
    CHECK(sum(numbers, numbers + 4) == 10);
    CHECK(sum(numbers + 1, numbers + 3) == 5);
}

TEST_CASE("an empty range has the sum 0") {
    const int numbers[] = {7};
    CHECK(sum(numbers, numbers) == 0);
    CHECK(sum(numbers + 1, numbers + 1) == 0);
    CHECK(sum(nullptr, nullptr) == 0);
}

TEST_CASE("sum never reads past the end") {
    const std::vector<int> numbers{5, 6};
    CHECK(sum(numbers.data(), numbers.data() + numbers.size()) == 11);
}

TEST_CASE("double_all changes a vector in place") {
    std::vector<int> numbers{1, -2, 3};
    double_all(numbers);
    CHECK(show(numbers) == "2 -4 6 ");
}

TEST_CASE("double_all works with arrays and with a part of them") {
    std::array<int, 4> numbers{1, 1, 1, 1};
    double_all(std::span(numbers).subspan(1, 2));
    CHECK(show(numbers) == "1 2 2 1 ");
}

TEST_CASE("trim_zeros removes zeros at both ends") {
    const std::vector<int> numbers{0, 0, 4, 0, 5, 0};
    CHECK(show(trim_zeros(numbers)) == "4 0 5 ");
    CHECK(show(trim_zeros(std::span(numbers).first(3))) == "4 ");
    CHECK(show(trim_zeros(std::span(numbers).subspan(2, 3))) == "4 0 5 ");
}

TEST_CASE("trim_zeros returns a view into the same memory") {
    const std::vector<int> numbers{0, 7, 0};
    const auto trimmed = trim_zeros(numbers);
    REQUIRE(trimmed.size() == 1);
    CHECK_MESSAGE(trimmed.data() == numbers.data() + 1, "the result should start at the second element of the original");
}

TEST_CASE("nothing remains of only zeros, or of nothing") {
    const std::vector<int> zeros{0, 0, 0};
    CHECK(trim_zeros(zeros).empty());
    CHECK(trim_zeros({}).empty());
}

TEST_CASE("best_group finds the neighbours with the highest sum") {
    const std::vector<int> numbers{1, 5, 6, 2};
    CHECK(best_group(numbers, 1) == 6);
    CHECK(best_group(numbers, 2) == 11);
    CHECK(best_group(numbers, 3) == 13);
    CHECK(best_group(numbers, 4) == 14);
}

TEST_CASE("the best group can be at the very end") {
    const std::vector<int> numbers{1, 1, 9, 9};
    CHECK(best_group(numbers, 2) == 18);
}

TEST_CASE("the best group of negative numbers is negative") {
    const std::vector<int> numbers{-5, -1, -2, -9};
    CHECK(best_group(numbers, 2) == -3);
}

TEST_CASE("impossible widths give 0") {
    const std::vector<int> numbers{1, 2};
    CHECK(best_group(numbers, 0) == 0);
    CHECK(best_group(numbers, 3) == 0);
    CHECK(best_group({}, 1) == 0);
}
