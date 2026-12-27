// many_results: solution

#pragma once

#include <format>
#include <string>
#include <vector>

struct Duration {
    int hours{0};
    int minutes{0};
    int seconds{0};
};

struct Range {
    int lowest{0};
    int highest{0};
};

inline Duration split(int total_seconds) {
    const int hours = total_seconds / 3600;
    const int minutes = total_seconds / 60 % 60;  // all minutes, without the full hours
    const int seconds = total_seconds % 60;
    return {hours, minutes, seconds};
    // With three ints it is easy to mix up the order. You can also name them:
    // return {.hours = hours, .minutes = minutes, .seconds = seconds};
}

inline std::string clock_text(int total_seconds) {
    // Unpacking is nice when you need all parts at once and the function is close by.
    // Otherwise `d.hours` is clearer, because it can't be mixed up.
    const auto [hours, minutes, seconds] = split(total_seconds);
    return std::format("{}:{:02}:{:02}", hours, minutes, seconds);
}

inline Range find_range(const std::vector<int>& temperatures) {
    if (temperatures.empty()) {
        return {};  // the first values from the struct: 0 and 0
    }
    // Start with a real element, not with 0. Otherwise 0 would win against a list of
    // negative numbers, although it isn't in there.
    Range range{temperatures[0], temperatures[0]};
    for (int t : temperatures) {
        if (t < range.lowest) {
            range.lowest = t;
        }
        if (t > range.highest) {
            range.highest = t;
        }
    }
    return range;
    // Older code returns std::pair or std::tuple, or fills reference parameters. A
    // struct is better: result.highest explains itself, result.second doesn't.
    // The standard library has std::ranges::minmax for this job. It returns a
    // struct as well.
}
