// break_continue: solution

#pragma once

#include <cstddef>
#include <vector>

inline int sale_total(const std::vector<int>& prices) {
    int total{0};
    for (int price : prices) {
        if (price == 0) {
            break;
        }
        // `if (price > 0) { total += price; }` works just as well here. continue
        // pays off when a lot of code follows: the odd cases are dealt with at
        // the top, and the rest of the loop is only about good prices.
        if (price < 0) {
            continue;
        }
        total += price;
    }
    return total;
}

inline int smallest_divisor(int n) {
    // The loop has no body worth mentioning: it counts until something fits. It
    // always ends, because n divides itself.
    int divisor{2};
    while (n % divisor != 0) {
        ++divisor;
    }
    return divisor;
    // For huge numbers you can stop as soon as divisor * divisor > n: if nothing
    // fitted until then, n is a prime number.
}

inline bool has_pair(const std::vector<int>& numbers, int sum) {
    // Here we need the positions, so index loops are right. The inner one starts
    // after `i`. That way no number meets itself, and no pair is tried twice.
    // std::size_t is the type that size() returns: a whole number, never negative.
    for (std::size_t i = 0; i < numbers.size(); ++i) {
        for (std::size_t j = i + 1; j < numbers.size(); ++j) {
            if (numbers[i] + numbers[j] == sum) {
                return true;  // leaves both loops; `break` would leave only the inner one
            }
        }
    }
    // Only now do we know that there is none. An `else return false;` inside the
    // loops, a classic mistake, would give up after the first pair.
    return false;
}
