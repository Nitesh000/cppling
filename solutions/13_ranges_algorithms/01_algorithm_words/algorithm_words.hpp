// algorithm_words: solution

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

inline int count_unpaid(const std::vector<Order>& orders) {
    // count_if returns a signed type as wide as a pointer. We promise an int,
    // so the cast says that we know about the difference.
    return static_cast<int>(std::ranges::count_if(orders, [](const Order& o) { return !o.paid; }));
}

inline bool all_paid(const std::vector<Order>& orders) {
    // all_of is true for an empty range. Mathematicians call that vacuous truth,
    // and it is nearly always what you want. &Order::paid works as a function
    // here: "take the member paid of each order".
    return std::ranges::all_of(orders, &Order::paid);
}

inline long long total_cents(const std::vector<Order>& orders) {
    // 0LL and not 0! With 0 every step would be squeezed into an int. This is
    // the most famous trap of accumulate, and compilers rarely warn about it.
    // C++23 has std::ranges::fold_left for the same job.
    return std::accumulate(orders.begin(), orders.end(), 0LL,
                           [](long long sum, const Order& o) { return sum + o.cents; });
}

inline std::optional<Order> first_order_of(const std::vector<Order>& orders, const std::string& customer) {
    // find with a projection: compare the member customer with the value.
    const auto it = std::ranges::find(orders, customer, &Order::customer);
    if (it == orders.end()) return std::nullopt;
    return *it;
}

inline std::string biggest_spender(const std::vector<Order>& orders) {
    // max_element returns the first of several equal maxima. On an empty range
    // it returns end, so the check has to come before the arrow.
    const auto it = std::ranges::max_element(orders, {}, &Order::cents);
    return it == orders.end() ? "" : it->customer;
}
