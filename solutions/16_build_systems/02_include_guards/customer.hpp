// include_guards: solution, part 2
#pragma once

#include <string>
#include <vector>

#include "money.hpp"
#include "order.hpp"

struct Customer {
    std::string name;
    std::vector<Order> orders;

    void buy(const std::string& item, Money price) { orders.push_back({item, price, this}); }
};

Money total(const Customer& customer);
