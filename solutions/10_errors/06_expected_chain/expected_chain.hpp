// expected_chain: solution

#pragma once

#include <charconv>
#include <expected>
#include <map>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

enum class OrderError { bad_format, bad_amount, unknown_item, sold_out };

inline std::string describe(OrderError e) {
    switch (e) {
        case OrderError::bad_format: return "I did not understand that";
        case OrderError::bad_amount: return "order at least one";
        case OrderError::unknown_item: return "we don't sell that";
        case OrderError::sold_out: return "not enough left";
    }
    std::unreachable();
}

struct Order {
    int amount;
    std::string item;
};

struct Product {
    int cents;
    int stock;
};

inline std::expected<Order, OrderError> parse_order(std::string_view text) {
    const char* begin = text.data();
    const char* end = begin + text.size();
    int amount = 0;
    // from_chars returns a pointer behind the number and an error code. It is
    // the fastest way to read a number, and never throws.
    auto [rest, error] = std::from_chars(begin, end, amount);
    if (error != std::errc{} || amount < 0) return std::unexpected(OrderError::bad_format);

    // At least one character must follow the space.
    if (end - rest < 2 || *rest != ' ') return std::unexpected(OrderError::bad_format);
    if (amount == 0) return std::unexpected(OrderError::bad_amount);
    return Order{amount, std::string(rest + 1, end)};
}

class Shop {
public:
    explicit Shop(std::map<std::string, Product> products) : products_(std::move(products)) {}

    std::expected<Order, OrderError> reserve(Order order) {
        auto found = products_.find(order.item);
        if (found == products_.end()) return std::unexpected(OrderError::unknown_item);
        if (found->second.stock < order.amount) return std::unexpected(OrderError::sold_out);
        found->second.stock -= order.amount;
        return order;
    }

    std::expected<int, OrderError> total_cents(std::string_view text) {
        // reserve can fail: and_then. The multiplication cannot: transform.
        return parse_order(text)
            .and_then([this](Order o) { return reserve(std::move(o)); })
            .transform([this](const Order& o) { return o.amount * products_.at(o.item).cents; });
        // Without the chain, every step needs
        //     if (!order) return std::unexpected(order.error());
        // Both styles are common. Long lambdas are a sign that plain `if`s
        // would be easier to read.
    }

    std::string receipt(std::string_view text) {
        // At the edge of the program the error becomes text. Keep the enum
        // until then: code can compare it, and a translation is easy.
        auto total = total_cents(text);
        if (!total) return "sorry: " + describe(total.error());
        return "total: " + std::to_string(*total);
    }

    int stock(const std::string& item) const { return products_.at(item).stock; }

private:
    std::map<std::string, Product> products_;
};
