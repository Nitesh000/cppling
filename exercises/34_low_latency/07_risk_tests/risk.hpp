// The last check before an order leaves the house.
#pragma once

#include <cstdint>
#include <cstdlib>

enum class Verdict { ok, bad_quantity, price_too_far, too_much_value, position_limit };

struct Limits {
    std::int64_t max_quantity = 1'000;    // per order
    std::int64_t max_value = 1'000'000;   // per order: quantity * price
    std::int64_t max_position = 5'000;    // how much we may own, or owe
    std::int64_t max_distance_percent = 10;  // from the last traded price
};

struct Order {
    bool buy = true;
    std::int64_t quantity = 0;
    std::int64_t price = 0;  // in cents
};

// position: what we own now. It is negative if we have sold more than we had.
// Every limit itself is still allowed. The checks run in this order, and the first
// problem is the one that is reported:
//   1. quantity from 1 to max_quantity
//   2. price at most max_distance_percent away from last_price, up or down
//   3. quantity * price at most max_value
//   4. the position after the trade, as a buy or as a sell, within +- max_position.
//      An order that brings the position closer to 0 is always fine here.
inline Verdict check_order(const Order& order, std::int64_t position, std::int64_t last_price, const Limits& limits) {
    if (order.quantity <= 0 || order.quantity > limits.max_quantity) return Verdict::bad_quantity;

    const std::int64_t distance = std::abs(order.price - last_price);
    if (distance * 100 > last_price * limits.max_distance_percent) return Verdict::price_too_far;

    if (order.quantity * order.price > limits.max_value) return Verdict::too_much_value;

    const std::int64_t after = order.buy ? position + order.quantity : position - order.quantity;
    if (std::abs(after) > limits.max_position && std::abs(after) > std::abs(position)) return Verdict::position_limit;

    return Verdict::ok;
}
