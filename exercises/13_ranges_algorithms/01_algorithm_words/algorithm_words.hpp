// algorithm_words: Say what, not how
//
// A hand-written loop says *how* something is done. The reader has to work out
// *what* it does. The standard library has a name for more than 100 common loops:
//
//     std::ranges::count_if(ages, is_adult)       how many?
//     std::ranges::find_if(ages, is_adult)        where is the first? (an iterator)
//     std::ranges::any_of(ages, is_adult)         is there one?  (also all_of, none_of)
//     std::ranges::max_element(ages)              where is the biggest? (an iterator)
//     std::accumulate(ages.begin(), ages.end(), 0)    add everything, starting at 0
//
// Two things to remember. "Nothing found" is reported as the end iterator, which
// you must not dereference. And accumulate calculates in the type of its
// starting value: 0 is an int, 0.0 is a double, 0LL is a long long.
// accumulate lives in <numeric>, the others in <algorithm>.
//
// YOUR TASK: write the five functions with algorithms. No for, no while.
//
// Check it:  ./cppling check algorithm_words
// Stuck?     ./cppling hint algorithm_words

#pragma once

#include <algorithm>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

struct Order {
    std::string customer;
    long long cents = 0;
    bool paid = false;
};

// How many orders aren't paid yet?
inline int count_unpaid(const std::vector<Order>& orders) {
    return -1;  // TODO
}

// True when every order is paid. No orders at all? Then nothing is open: true.
inline bool all_paid(const std::vector<Order>& orders) {
    return false;  // TODO
}

// The sum of all orders, in cents. It may be more than an int can hold.
inline long long total_cents(const std::vector<Order>& orders) {
    return -1;  // TODO
}

// The first order of this customer, or nothing.
inline std::optional<Order> first_order_of(const std::vector<Order>& orders, const std::string& customer) {
    return std::nullopt;  // TODO
}

// The customer with the most expensive single order. The first one wins a tie.
// Without orders: an empty string.
inline std::string biggest_spender(const std::vector<Order>& orders) {
    return "?";  // TODO
}
