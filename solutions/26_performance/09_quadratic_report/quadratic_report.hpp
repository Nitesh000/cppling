// quadratic_report: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <unordered_set>
#include <vector>

#include "num.hpp"

struct Range {
    Num from;
    Num to;  // still inside the range
};

// Does any value occur more than once?
inline bool has_duplicate(const std::vector<Num>& values) {
    // Remember what we have seen. insert() reports whether the value was new, so one search per value is enough, and we
    // can still stop at the first duplicate.
    // The alternative is to sort a copy and call std::ranges::adjacent_find: n * log(n) steps, but no node per value.
    // In practice it is often just as fast.
    std::unordered_set<Num> seen;
    seen.reserve(values.size());
    return std::ranges::any_of(values, [&](Num v) { return !seen.insert(v).second; });
}

// The sums of all windows with `length` values: window_sums({1, 2, 3, 4}, 2) is {3, 5, 7}.
inline std::vector<Num> window_sums(const std::vector<Num>& values, std::size_t length) {
    std::vector<Num> sums;
    if (length > values.size()) return sums;
    sums.reserve(values.size() - length + 1);

    Num sum;
    for (std::size_t i = 0; i < length; ++i) sum += values[i];
    sums.push_back(sum);
    // The next window differs by two values only: one enters on the right, one leaves on the left. (With floating point
    // numbers, small rounding errors pile up over time. Then start afresh now and again.)
    for (std::size_t i = length; i < values.size(); ++i) {
        sum += values[i];
        sum -= values[i - length];
        sums.push_back(sum);
    }
    return sums;
}

// For each range: how many values lie inside? A range whose `from` is above its `to` contains nothing.
inline std::vector<std::size_t> count_in_ranges(std::vector<Num> values, const std::vector<Range>& ranges) {
    // Sorting costs n * log(n) once. After that, each question needs only two binary searches. For a single question it
    // wouldn't pay off: then the simple loop is the better algorithm.
    std::ranges::sort(values);
    std::vector<std::size_t> counts;
    counts.reserve(ranges.size());
    for (const auto& r : ranges) {
        const auto first = std::ranges::lower_bound(values, r.from);  // the first value >= from
        const auto last = std::ranges::upper_bound(values, r.to);     // the first value > to
        // For a range that is upside down, first lies behind last.
        counts.push_back(first < last ? static_cast<std::size_t>(last - first) : 0);
    }
    return counts;
}
