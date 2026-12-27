// include_guards: Headers that include each other
//
// `#include` is copy and paste. If a header arrives twice in the same .cpp
// file, its structs are defined twice, and that is an error. So every header
// needs protection, one of these two:
//
//     #ifndef SHOP_PRICE_HPP        #pragma once
//     #define SHOP_PRICE_HPP        ...
//     ...
//     #endif
//
// That doesn't help when two headers need EACH OTHER: one of them has to come
// first. The way out: a pointer or reference to a type doesn't need its
// definition, only the promise that it exists. This is a forward declaration:
//
//     class Engine;                 // defined somewhere else
//     struct Car { Engine* engine; };
//
// YOUR TASK: repair money.hpp, order.hpp and customer.hpp. Each of them must
// work when it is included alone, twice, and in any order. Don't move code
// between the files, and don't change the .cpp files.
//
// Check it:  ./cppling check include_guards
// Stuck?     ./cppling hint include_guards

#include <string>

#include "customer.hpp"
#include "money.hpp"

struct Order {
    std::string item;
    Money price;
    const Customer* buyer = nullptr;
};

// "Ada buys a kettle for 25.00"
std::string describe(const Order& order);
