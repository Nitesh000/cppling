// break_continue: Leaving early
//
// Two words change how a loop runs:
//
//     for (int day : days) {
//         if (day == rest_day) { continue; }   // skip the rest of this round, go to the next
//         if (day == holiday)  { break; }      // leave the loop, carry on below it
//         work();
//     }
//
// Both belong to the innermost loop around them. To leave two loops at once, the
// simplest way is a function: `return` ends all of them together.
//
// YOUR TASK: write the three functions.
//
// Check it:  ./cppling check break_continue
// Stuck?     ./cppling hint break_continue

#pragma once

#include <vector>

// A cash register types a list of prices. A 0 means "end of the sale": ignore it
// and everything after it. A negative number is a mistake: skip it.
// {5, -2, 10, 0, 99} gives 15.
inline int sale_total(const std::vector<int>& prices) {
    // TODO
    return 0;
}

// The smallest number from 2 on that divides n without a rest. n is at least 2.
// 15 gives 3, 8 gives 2. A prime number such as 7 gives itself.
inline int smallest_divisor(int n) {
    // TODO
    return 0;
}

// Are there two numbers at different places in the list whose sum is `sum`?
// {1, 4, 6} and 10: true (4 + 6). {5, 1} and 10: false, the 5 is there only once.
// {5, 5} and 10: true.
inline bool has_pair(const std::vector<int>& numbers, int sum) {
    // TODO
    return false;
}
