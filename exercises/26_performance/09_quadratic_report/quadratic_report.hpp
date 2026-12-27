// quadratic_report: The report that never ends
//
// All tricks of this chapter make a program perhaps 2 to 20 times faster. A better ALGORITHM can make it a million times
// faster. What counts is how the work grows with the size n of the input:
//
//     n              n steps     n * log2(n)        n * n
//     1 000          1 000       10 000             1 000 000
//     1 000 000      1 ms        20 ms              17 minutes      (at 1 ns per step)
//
// Quadratic code is dangerous because it looks innocent, and is fast in every test with ten elements. Look for a loop
// inside a loop, also a hidden one: std::find, vector::erase, or a function call that contains a loop.
//
// The usual remedies: remember what you have seen (a hash set), sort first and then search in halves (binary search), or
// update the last result instead of computing the next one from scratch.
//
// YOUR TASK: a daily report was fine when the company was small. Now it takes all night. Give each function a better
// algorithm with the same results. n is the number of values, q the number of ranges. Type Num counts every step.
//   - has_duplicate: about n steps, or n * log(n)
//   - window_sums: about 2n steps, no matter how long the window is
//   - count_in_ranges: about (n + q) * log(n) steps
//
// Check it:  ./cppling check quadratic_report
// Stuck?     ./cppling hint quadratic_report

#pragma once

#include <cstddef>
#include <vector>

#include "num.hpp"

struct Range {
    Num from;
    Num to;  // still inside the range
};

// Does any value occur more than once?
inline bool has_duplicate(const std::vector<Num>& values) {
    for (std::size_t i = 0; i < values.size(); ++i)
        for (std::size_t j = i + 1; j < values.size(); ++j)
            if (values[i] == values[j]) return true;
    return false;
}

// The sums of all windows with `length` values: window_sums({1, 2, 3, 4}, 2) is {3, 5, 7}.
// Empty if the window is longer than the data. length is at least 1.
inline std::vector<Num> window_sums(const std::vector<Num>& values, std::size_t length) {
    std::vector<Num> sums;
    for (std::size_t start = 0; start + length <= values.size(); ++start) {
        Num sum;
        for (std::size_t i = start; i < start + length; ++i) sum += values[i];
        sums.push_back(sum);
    }
    return sums;
}

// For each range: how many values lie inside? A range whose `from` is above its `to` contains nothing.
inline std::vector<std::size_t> count_in_ranges(const std::vector<Num>& values, const std::vector<Range>& ranges) {
    std::vector<std::size_t> counts;
    for (const auto& r : ranges) {
        std::size_t n = 0;
        for (const auto& v : values)
            if (r.from <= v && v <= r.to) ++n;
        counts.push_back(n);
    }
    return counts;
}
