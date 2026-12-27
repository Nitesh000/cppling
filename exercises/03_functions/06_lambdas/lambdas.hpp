// lambdas: Small functions without a name
//
// Many functions of the standard library want another function from you: "sort these,
// but how?" or "count those, but which ones?". A lambda is a function you write right
// where it is needed:
//
//     auto is_even = [](int n) { return n % 2 == 0; };
//     is_even(4);                                        // true
//     std::ranges::count_if(numbers, is_even);           // how many are even?
//     std::ranges::count_if(numbers, [](int n) { return n % 2 == 0; });   // in one go
//
// It can use the variables around it, if you name them in the square brackets. That is
// called capturing:
//
//     [limit]     a copy of limit
//     [&sum]      the original, by reference: the lambda can change it
//
// The result type is worked out from the `return`.
//
// YOUR TASK: write the three functions. Each one needs a single lambda and one of these:
//
//     std::ranges::count_if(list, test)       how many elements pass the test?
//     std::ranges::sort(list, comes_before)   comes_before(a, b): must a stand before b?
//     std::ranges::for_each(list, action)     calls action with each element
//
// Check it:  ./cppling check lambdas
// Stuck?     ./cppling hint lambdas

#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

// How many words have more than `limit` characters? word.size() is the length.
inline int count_longer_than(const std::vector<std::string>& words, std::size_t limit) {
    // TODO
    return 0;
}

// Sorts the words by length, longest first. Words of the same length are sorted
// alphabetically: a < b also works for texts.
// `words` is a copy that belongs to the function, so sort it and return it.
inline std::vector<std::string> longest_first(std::vector<std::string> words) {
    // TODO
    return words;
}

// Joins the words with a dash: {"a", "b", "c"} becomes "a-b-c". An empty list gives "".
// Use for_each with a lambda that changes `text`.
inline std::string join(const std::vector<std::string>& words) {
    std::string text;
    // TODO
    return text;
}
