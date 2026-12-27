// range_for: One after the other
//
// A std::vector is a list of values of one type. Chapter 4 is all about it. Here
// you only need to know how to walk through one. The range-based for loop
// visits every element, without counting:
//
//     std::vector<int> ages{31, 8, 65};
//     for (int age : ages) {              // read it as: for each age in ages
//         std::cout << age << '\n';
//     }
//
// In each round `age` is a copy of the element. With an & after the type it is
// the element itself. That is called a reference:
//
//     for (int& age : ages) { ++age; }    // now everybody in the list is a year older
//
// The old way, with an index, still exists: ages[0] is the first element and
// ages[ages.size() - 1] the last one. Nothing stops you from reading past the end,
// except the AddressSanitizer that this course switches on. It stops the program and
// reports a "heap-buffer-overflow", with the name of the function that did it.
//
// YOUR TASK: each of the three functions has a bug. Find and repair them.
//
// Check it:  ./cppling check range_for
// Stuck?     ./cppling hint range_for

#pragma once

#include <cstddef>
#include <string>
#include <vector>

// Adds `amount` to every price in the list.
// (The & after the type of `prices` means: we work on the caller's list, not on a copy.)
inline void raise_all(std::vector<int>& prices, int amount) {
    for (int price : prices) {
        price += amount;
    }
}

// The sum of all prices. An empty list costs 0.
inline int total(const std::vector<int>& prices) {
    int sum{0};
    for (std::size_t i = 0; i <= prices.size(); ++i) {
        sum += prices[i];
    }
    return sum;
}

// How many vowels (a, e, i, o, u) are in a text of small letters?
// A std::string is a row of characters, so the same loop works.
inline int count_vowels(const std::string& text) {
    for (char c : text) {
        int vowels{0};
        if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u') {
            ++vowels;
        }
        return vowels;
    }
    return 0;
}
