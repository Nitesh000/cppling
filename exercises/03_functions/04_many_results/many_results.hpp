// many_results: More than one answer
//
// A function returns one value. To return several, put them into a struct: a type
// of your own, made of named parts.
//
//     struct Point {
//         int x{0};
//         int y{0};
//     };
//
//     Point mirror(Point p) { return {p.y, p.x}; }   // the parts, in order
//
//     Point a = mirror({3, 5});    // use a.x and a.y
//     auto [x, y] = mirror({3, 5});  // or unpack it into two new variables
//
// The last line is called a structured binding. It takes the parts by position, and
// you choose the names.
//
// YOUR TASK: write the three functions.
//
// Check it:  ./cppling check many_results
// Stuck?     ./cppling hint many_results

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

// Splits a number of seconds (0 or more): 3725 is 1 hour, 2 minutes and 5 seconds.
inline Duration split(int total_seconds) {
    // TODO
    return {};
}

// Shows a number of seconds as a clock does: 3725 becomes "1:02:05".
// Use split() with a structured binding. The pattern {:02} fills up with zeros.
inline std::string clock_text(int total_seconds) {
    // TODO
    return "";
}

// The lowest and the highest temperature in a list. For an empty list, both are 0.
inline Range find_range(const std::vector<int>& temperatures) {
    // TODO
    return {};
}
