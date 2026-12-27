// vector_basics: solution

#pragma once

#include <cstddef>
#include <vector>

// Returns only the even numbers, in the same order.
inline std::vector<int> evens(const std::vector<int>& numbers) {
    std::vector<int> result;
    for (int n : numbers) {
        // -3 % 2 is -1 in C++, not 1. Comparing with 0 is right for all numbers,
        // while a test for odd numbers such as `n % 2 == 1` misses negative ones.
        if (n % 2 == 0) result.push_back(n);
    }
    return result;
}

// Returns the largest number, or 0 when the list is empty.
inline int largest(const std::vector<int>& numbers) {
    if (numbers.empty()) return 0;
    // Start with a number from the list, not with 0: otherwise 0 would "win"
    // against a list of negative numbers.
    int best = numbers[0];
    for (int n : numbers) {
        if (n > best) best = n;
    }
    return best;
    // Later in this chapter you meet std::ranges::max, which does the same.
}

// Returns the last `count` numbers, or all when there are fewer.
inline std::vector<int> last_n(const std::vector<int>& numbers, std::size_t count) {
    // Sizes are unsigned: `2 - 10` would not be negative but gigantic. So
    // compare first and subtract only when it is safe.
    std::size_t start = 0;
    if (count < numbers.size()) start = numbers.size() - count;

    std::vector<int> result;
    for (std::size_t i = start; i < numbers.size(); ++i) {
        result.push_back(numbers[i]);
    }
    return result;
    // A shorter way uses positions (iterators) in the list:
    //     return std::vector<int>(numbers.end() - k, numbers.end());
}
