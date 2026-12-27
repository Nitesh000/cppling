// vector_basics: Lists that grow
//
// A `std::vector` is a list of values of one type. It grows when you add to it:
//
//     std::vector<std::string> pets{"cat", "dog"};
//     pets.push_back("fish");       // now 3 pets
//     pets[0]                       // "cat": counting starts at 0
//     pets.size()                   // 3
//     pets.empty()                  // false
//     for (const std::string& pet : pets) { ... }
//
// Reading `pets[7]` when there are only 3 pets is a mistake that C++ doesn't
// have to report: anything may happen. So always think about the empty list.
//
// YOUR TASK: write the three functions. Each one has a comment that says what
// it returns. Loops are all you need, no library algorithms yet.
//
// Check it:  ./cppling check vector_basics
// Stuck?     ./cppling hint vector_basics

#pragma once

#include <cstddef>
#include <vector>

// Returns only the even numbers, in the same order.
inline std::vector<int> evens(const std::vector<int>& numbers) {
    // TODO
    return numbers;
}

// Returns the largest number, or 0 when the list is empty.
// Careful: all numbers may be negative.
inline int largest(const std::vector<int>& numbers) {
    // TODO
    if (numbers.empty()) return 1;
    return 0;
}

// Returns the last `count` numbers, in the same order. When the list has fewer
// than `count` numbers, returns all of them.
inline std::vector<int> last_n(const std::vector<int>& numbers, std::size_t count) {
    // TODO
    if (count == 0) return numbers;
    return {};
}
