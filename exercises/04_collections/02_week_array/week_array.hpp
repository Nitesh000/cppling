// week_array: Seven days, always
//
// Some lists never change their size: 7 days, 12 months, 3 coordinates. For
// those there is `std::array`. The size is part of the type:
//
//     std::array<int, 3> point{4, 5, 6};
//     point[1]        // 5, like a vector
//     point.size()    // 3, and it can never be anything else
//     std::array<int, 3> zeros{};    // the {} fills it with 0
//
// There is no push_back. In return the values sit directly inside the
// variable, with no extra memory to ask for, and the compiler rejects a list
// of the wrong size.
//
// `list.at(i)` works like `list[i]`, but checks the position and stops with an
// error (it throws `std::out_of_range`) when it doesn't exist.
//
// YOUR TASK: write the three functions. `Week` is a short name for the array
// type. Day 0 is Monday, day 6 is Sunday.
//
// Check it:  ./cppling check week_array
// Stuck?     ./cppling hint week_array

#pragma once

#include <array>
#include <cstddef>

using Week = std::array<int, 7>;  // one whole number per day

// Returns the average of the seven temperatures, with the part after the point.
inline double average(const Week& temperatures) {
    // TODO
    return temperatures[0];
}

// Returns the position (0 to 6) of the warmest day. When several days are
// equally warm, returns the first of them.
inline std::size_t warmest_day(const Week& temperatures) {
    // TODO
    return temperatures.size();
}

// Returns how much warmer each day was than the day before. A colder day gives
// a negative number. Seven days have only six such steps, so look at the type.
inline std::array<int, 6> changes(const Week& temperatures) {
    // TODO
    std::array<int, 6> result{};
    result[0] = temperatures[0];
    return result;
}
