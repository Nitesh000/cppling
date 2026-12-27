// order_total: Order up!
//
// A `struct` bundles values that belong together, and gives each a name:
//
//     struct Point {
//         int x = 0;        // a member, with the value it starts with
//         int y = 0;
//     };                    // note the semicolon
//
//     Point p{3, 4};              // in the order of the members
//     Point q{.x = 3, .y = 4};    // the same, with names
//     Point r;                    // x and y are 0
//     p.x = 10;
//
// Always give numbers a starting value. Without `= 0`, `Point r;` would contain
// whatever was in memory before.
//
// YOUR TASK:
//   1. A customer wants two teas, but an Item doesn't know how many there are.
//      Add a member `quantity`, a whole number that starts at 1. Put it after
//      the price.
//   2. Write total and most_expensive.
//
// Prices are whole cents. Never use `double` for money: 0.1 + 0.2 isn't 0.3
// there.
//
// Check it:  ./cppling check order_total
// Stuck?     ./cppling hint order_total

#pragma once

#include <string>
#include <vector>

struct Item {
    std::string name;
    int price_cents = 0;  // the price of one piece
};

struct Order {
    std::string customer;
    std::vector<Item> items;
};

// Returns what the whole order costs, in cents.
inline int total(const Order& order) {
    // TODO
    return -static_cast<int>(order.items.size());
}

// Returns a copy of the item with the highest price for ONE piece. When there
// are several, returns the first. An empty order gives an Item without a name
// that costs 0.
inline Item most_expensive(const Order& order) {
    // TODO
    Item best;
    best.name = order.customer;
    return best;
}
