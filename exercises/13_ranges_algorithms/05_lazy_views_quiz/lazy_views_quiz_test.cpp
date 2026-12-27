#include "lazy_views_quiz.hpp"

#include <doctest/doctest.h>

#include <ranges>
#include <vector>

namespace {
int calls = 0;
auto square = [](int n) { return ++calls, n * n; };
auto even = [](int n) { return ++calls, n % 2 == 0; };
std::vector<int> numbers() {
    calls = 0;
    return {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
}
int sum = 0;
}  // namespace

TEST_CASE("question 1: building a view") {
    auto v = numbers();
    [[maybe_unused]] auto view = v | std::views::transform(square);
    const bool right = answer1 == calls;
    CHECK_MESSAGE(right, "question 1: not yet. Did anybody read an element?");
}

TEST_CASE("question 2: two loops over a transform") {
    auto v = numbers();
    auto view = v | std::views::transform(square);
    for (int x : view) sum += x;
    for (int x : view) sum += x;
    const bool right = answer2 == calls;
    CHECK_MESSAGE(right, "question 2: not yet. Does a view store what it calculated?");
}

TEST_CASE("question 3: changing the data after building the view") {
    auto v = numbers();
    auto view = v | std::views::transform(square);
    v[0] = 7;
    const bool right = answer3 == *view.begin();
    CHECK_MESSAGE(right, "question 3: not yet. Does the view have its own copy of the numbers, and when does it calculate?");
}

TEST_CASE("question 4: transform, then filter") {
    auto v = numbers();
    for (int x : v | std::views::transform(square) | std::views::filter(even)) sum += x;
    // Only the calls of `square` count: `even` runs once per element.
    const bool right = answer4 == calls - static_cast<int>(v.size());
    CHECK_MESSAGE(right, "question 4: not yet. Which elements are read once, and which are read again?");
}

TEST_CASE("question 5: filter, then transform") {
    auto v = numbers();
    for (int x : v | std::views::filter(even) | std::views::transform(square)) sum += x;
    const bool right = answer5 == calls - static_cast<int>(v.size());
    CHECK_MESSAGE(right, "question 5: not yet. Which numbers get as far as `square`?");
}

TEST_CASE("question 6: filter, then take") {
    auto v = numbers();
    for (int x : v | std::views::filter(even) | std::views::take(2)) sum += x;
    const bool right = answer6 == calls;
    CHECK_MESSAGE(right, "question 6: not yet. What does ++it do after the second element was used?");
}

TEST_CASE("question 7: the order of the pipeline") {
    auto v = numbers();
    auto view = v | std::views::take(3) | std::views::reverse;
    const bool right = answer7 == *view.begin();
    CHECK_MESSAGE(right, "question 7: not yet. Read the pipeline from left to right");
}
