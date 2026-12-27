// order_total: solution

#pragma once

#include <string>
#include <vector>

struct Item {
    std::string name;  // a std::string starts empty, so it needs no `= ""`
    int price_cents = 0;
    // The unit is part of the name above, because `price` alone makes people
    // guess. The default 1 is friendly: most orders contain one of each.
    int quantity = 1;
};

struct Order {
    std::string customer;
    std::vector<Item> items;
};

inline int total(const Order& order) {
    int sum = 0;
    // const& in the loop: without it, every round copies an Item with its name.
    for (const Item& item : order.items) sum += item.price_cents * item.quantity;
    return sum;
}

inline Item most_expensive(const Order& order) {
    // An empty Item is a start that loses against everything that costs money.
    Item best;
    if (!order.items.empty()) best = order.items[0];
    for (const Item& item : order.items) {
        if (item.price_cents > best.price_cents) best = item;  // copies all members
    }
    return best;
    // "Nothing found" as a special value is a bit vague. std::optional, in the
    // chapter on errors, says it more clearly.
}
