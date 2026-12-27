// span_walk: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <span>

inline int sum(const int* first, const int* last) {
    int total = 0;
    // `first` is our own copy of the address, so it can be the walker. The
    // question comes before the reading: that's why an empty range is fine.
    for (; first != last; ++first) total += *first;
    return total;
    // Iterators were modelled on this: begin() and end() form the same kind of
    // range, and std::accumulate(first, last, 0) is this loop.
}

inline void double_all(std::span<int> numbers) {
    // The span itself is passed by value, which copies a pointer and a size.
    // The `&` is needed to reach the elements instead of copies.
    for (int& n : numbers) n *= 2;
}

inline std::span<const int> trim_zeros(std::span<const int> numbers) {
    // empty() must be asked first: front() of an empty span doesn't exist.
    while (!numbers.empty() && numbers.front() == 0) numbers = numbers.subspan(1);
    while (!numbers.empty() && numbers.back() == 0) numbers = numbers.first(numbers.size() - 1);
    return numbers;
}

inline int best_group(std::span<const int> numbers, std::size_t width) {
    if (width == 0 || width > numbers.size()) return 0;

    // A sliding window: when the group moves by one, a single number leaves and
    // a single one enters. So we don't have to add up everything again.
    //
    //     [ 1   5 ] 6   2      ->      1 [ 5   6 ] 2
    int current = 0;
    for (int n : numbers.first(width)) current += n;

    int best = current;  // not 0, because all sums may be negative
    for (std::size_t i = width; i < numbers.size(); ++i) {
        current += numbers[i] - numbers[i - width];
        best = std::max(best, current);
    }
    return best;
    // Summing each `numbers.subspan(i, width)` is shorter and just as correct.
    // It only gets slow when both the data and the width are large.
}
