// views_pipeline: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <ranges>
#include <string>
#include <vector>

// One helper instead of the same three lines in every function. With a newer
// compiler, end the pipelines with `| std::ranges::to<std::vector>()` instead.
template <class T>
std::vector<T> collect(auto&& range) {
    std::vector<T> out;
    std::ranges::copy(range, std::back_inserter(out));
    return out;
}

inline std::vector<int> first_squares(std::size_t count, const std::function<bool(int)>& wanted) {
    // The order matters. Filter comes before transform, because `wanted` is about
    // the number and not about its square. take comes last, and it is what makes
    // the endless iota safe. std::ref avoids copying the std::function.
    return collect<int>(std::views::iota(1) | std::views::filter(std::ref(wanted)) |
                        std::views::transform([](int n) { return n * n; }) |
                        std::views::take(static_cast<std::ptrdiff_t>(count)));
}

inline std::vector<std::string> affordable(const std::map<std::string, int>& prices, int limit) {
    // A map is a range of pairs. Filter needs both halves, so keys comes after it.
    // [&] is fine here, because the view doesn't live longer than `limit`.
    return collect<std::string>(prices | std::views::filter([&](const auto& p) { return p.second <= limit; }) |
                                std::views::keys);
}

inline std::vector<std::string> newest(const std::vector<std::string>& log, std::size_t count) {
    // take never runs past the end, so there is no size to compare by hand.
    return collect<std::string>(log | std::views::reverse | std::views::take(static_cast<std::ptrdiff_t>(count)));
}

inline std::vector<std::string> between_marks(const std::vector<std::string>& lines) {
    // drop_while stops *at* BEGIN, so one more line has to go. drop(1) of an
    // empty range is simply empty, which covers the case without BEGIN.
    return collect<std::string>(lines | std::views::drop_while([](const auto& l) { return l != "BEGIN"; }) |
                                std::views::drop(1) |
                                std::views::take_while([](const auto& l) { return l != "END"; }));
}
