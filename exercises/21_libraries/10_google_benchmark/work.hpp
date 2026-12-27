#pragma once

#include <algorithm>
#include <cstddef>
#include <sstream>
#include <string>
#include <vector>

// Notes what the benchmarks do, so that the tests can judge them.
struct Observed {
    int texts_made = 0;
    int counts = 0;
    std::size_t last_word_count = 0;
    int sorts = 0;
    int sorts_of_sorted_numbers = 0;
    std::size_t last_sort_size = 0;
};
inline Observed observed;

// A text with this many words.
inline std::string make_text(std::size_t words) {
    ++observed.texts_made;
    std::string text;
    for (std::size_t i = 0; i < words; ++i) text += i % 3 ? "word " : "another ";
    return text;
}

inline std::size_t count_words(const std::string& text) {
    std::istringstream in(text);
    std::size_t n = 0;
    for (std::string word; in >> word;) ++n;
    ++observed.counts;
    observed.last_word_count = n;
    return n;
}

// This many numbers, in a wild order.
inline std::vector<int> make_numbers(std::size_t count) {
    std::vector<int> numbers(count);
    unsigned x = 12345;
    for (int& n : numbers) n = static_cast<int>((x = x * 1103515245u + 12345u) >> 8);
    return numbers;
}

inline void sort_numbers(std::vector<int>& numbers) {
    ++observed.sorts;
    observed.last_sort_size = numbers.size();
    if (std::ranges::is_sorted(numbers)) ++observed.sorts_of_sorted_numbers;
    std::ranges::sort(numbers);
}
