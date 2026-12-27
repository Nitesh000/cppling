// views_pipeline: Pipelines
//
// Algorithms do their work at once and need a place for the result. A *view*
// is different: a small object that knows how to walk over somebody else's data.
// Views are connected with `|`, read from left to right:
//
//     std::vector<int> ages{15, 40, 22, 70, 31};
//     auto v = ages | std::views::filter(is_adult)      // only some elements
//                   | std::views::transform(half)       // changed elements
//                   | std::views::take(2);              // at most two
//     for (int n : v) ...                               // 20 11
//
// Nothing is copied, and nothing is calculated before the loop asks for it. So a
// view can even be endless: std::views::iota(1) counts 1, 2, 3, ... for ever.
// More of them: drop, take_while, drop_while, reverse, keys, values, join, split.
//
// A view doesn't own its data. To keep the results, copy them into a container:
//
//     std::vector<int> kept;
//     std::ranges::copy(v, std::back_inserter(kept));
//
// (C++23 also has std::ranges::to<std::vector>(), but GCC 13 doesn't know it.)
//
// YOUR TASK: write the four functions as pipelines, without loops that calculate.
//
// Check it:  ./cppling check views_pipeline
// Stuck?     ./cppling hint views_pipeline

#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <ranges>
#include <string>
#include <vector>

// The squares of the first `count` numbers (starting at 1) that `wanted` accepts.
// Three wanted even numbers give 4 16 36. Nobody knows how far you need to
// count, but don't ask `wanted` about thousands of numbers that you don't need.
inline std::vector<int> first_squares(std::size_t count, const std::function<bool(int)>& wanted) {
    return {};  // TODO
}

// The names of all products that cost at most `limit`, in the order of the map.
inline std::vector<std::string> affordable(const std::map<std::string, int>& prices, int limit) {
    return {};  // TODO
}

// The newest `count` messages, newest first. New messages are at the end of `log`.
inline std::vector<std::string> newest(const std::vector<std::string>& log, std::size_t count) {
    return {};  // TODO
}

// The text between "BEGIN" and "END". Lines outside, and the two marks
// themselves, are left out. Without BEGIN the result is empty; without END it
// goes on until the last line.
inline std::vector<std::string> between_marks(const std::vector<std::string>& lines) {
    return {};  // TODO
}
