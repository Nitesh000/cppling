// include_guards: solution
#pragma once

#include <string>

#include "money.hpp"

// Order only stores a pointer, so the promise "Customer exists" is enough, and
// the circle is broken. Which side to break? Customer holds a vector<Order>
// and creates orders, so it needs the full definition. Order doesn't.
//
// Forward declarations also make builds faster: whoever includes this file
// doesn't have to read customer.hpp. A .cpp file that looks INTO a customer
// includes customer.hpp itself, as shop.cpp does.
struct Customer;

struct Order {
    std::string item;
    Money price;
    const Customer* buyer = nullptr;
};

std::string describe(const Order& order);
