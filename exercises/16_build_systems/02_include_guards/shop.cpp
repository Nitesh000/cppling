#include "customer.hpp"
#include "money.hpp"
#include "order.hpp"

std::string to_text(Money m) {
    std::string rest = std::to_string(m.cents % 100);
    if (rest.size() < 2) rest = "0" + rest;
    return std::to_string(m.cents / 100) + "." + rest;
}

std::string describe(const Order& order) {
    return order.buyer->name + " buys a " + order.item + " for " + to_text(order.price);
}

Money total(const Customer& customer) {
    Money sum;
    for (const Order& o : customer.orders) sum.cents += o.price.cents;
    return sum;
}
