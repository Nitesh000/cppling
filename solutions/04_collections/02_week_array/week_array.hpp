// week_array: solution

#pragma once

#include <array>
#include <cstddef>

using Week = std::array<int, 7>;

inline double average(const Week& temperatures) {
    // Adding up in a double makes the division below a division with a point.
    // With `int sum`, `sum / 7` would throw the rest away.
    double sum = 0;
    for (int t : temperatures) sum += t;
    // size() instead of 7: if Week ever changes, this line stays right.
    return sum / static_cast<double>(temperatures.size());
}

inline std::size_t warmest_day(const Week& temperatures) {
    // We remember the position. The temperature is one lookup away, while the
    // other direction would need a search.
    std::size_t best = 0;
    for (std::size_t day = 1; day < temperatures.size(); ++day) {
        // `>` and not `>=`, so that an equally warm later day doesn't win.
        if (temperatures[day] > temperatures[best]) best = day;
    }
    return best;
}

inline std::array<int, 6> changes(const Week& temperatures) {
    std::array<int, 6> result{};
    // The loop counts over the result, so `day + 1` is at most 6. Counting over
    // all 7 days would read one element too many: the classic off-by-one bug.
    for (std::size_t day = 0; day < result.size(); ++day) {
        result[day] = temperatures[day + 1] - temperatures[day];
    }
    return result;
}

// When do professionals choose std::array? When the size is known while writing
// the program and small. Everything else is a std::vector. The old form
// `int week[7]` still exists, but it can't be copied or returned.
