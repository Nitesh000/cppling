// range_for: solution

#pragma once

#include <string>
#include <vector>

inline void raise_all(std::vector<int>& prices, int amount) {
    // Without the &, each round changed a copy and threw it away.
    for (int& price : prices) {
        price += amount;
    }
}

inline int total(const std::vector<int>& prices) {
    // The index loop used <=, so it also read prices[size], one past the end. `<`
    // repairs it. A loop without an index can't make this mistake at all, so
    // use an index only when you really need the position.
    int sum{0};
    for (int price : prices) {
        sum += price;
    }
    return sum;
    // The standard library has this ready: std::accumulate, in <numeric>.
}

inline int count_vowels(const std::string& text) {
    // What should survive from one round to the next has to be created before the
    // loop. And `return` ends the whole function, so it belongs after the loop.
    int vowels{0};
    for (char c : text) {
        if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u') {
            ++vowels;
        }
    }
    return vowels;
    // For a list of big things such as std::string, write
    // `for (const auto& word : words)`: no copies, and no accidental changes.
}
