// expected_chain: A value or a reason
//
// `std::optional` says "nothing", but not why. `std::expected<T, E>` (C++23)
// holds either a T or an error of type E:
//
//     std::expected<double, std::string> root(double x) {
//         if (x < 0) return std::unexpected("negative");   // the error
//         return std::sqrt(x);                             // the value
//     }
//
//     auto r = root(-1);
//     if (r) use(*r); else report(r.error());
//
// When to use which? Exceptions are good for rare problems that are handled far
// away. `expected` is good for problems that happen every day, like bad input:
// the possible errors are part of the function's type.
//
// The steps can be chained like railway points. After the first error, the train
// stays on the error track and the remaining steps are skipped:
//
//     value track   --> parse --> check --> price --> result
//                         \         \
//     error track   -------+---------+--------------> error
//
//     .and_then(f)          f(value) returns an expected and may fail
//     .transform(f)         f(value) returns a plain value
//     .transform_error(f)   f(error) returns a different error
//
// YOUR TASK:
//   1. parse_order reads "3 apples": digits, one space, a name. Everything else
//      is OrderError::bad_format, also a number that doesn't fit into an int.
//      An amount of zero is OrderError::bad_amount.
//   2. Shop::reserve takes the amount out of the stock and returns the order
//      unchanged. OrderError::unknown_item and OrderError::sold_out are possible.
//   3. Shop::total_cents chains parse_order, reserve and the calculation of the
//      price (amount * cents for one).
//   4. Shop::receipt returns "total: 90" or "sorry: " + describe(error).
//
// Check it:  ./cppling check expected_chain
// Stuck?     ./cppling hint expected_chain

#pragma once

#include <expected>
#include <map>
#include <string>
#include <string_view>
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
    // Tip: std::from_chars (in <charconv>) reads a number without throwing.
    (void)text;  // TODO
    return Order{0, "TODO"};
}

class Shop {
public:
    explicit Shop(std::map<std::string, Product> products) : products_(std::move(products)) {}

    std::expected<Order, OrderError> reserve(Order order) {
        // TODO
        return order;
    }

    std::expected<int, OrderError> total_cents(std::string_view text) {
        (void)text;  // TODO
        return 0;
    }

    std::string receipt(std::string_view text) {
        (void)text;  // TODO
        return "";
    }

    int stock(const std::string& item) const { return products_.at(item).stock; }

private:
    std::map<std::string, Product> products_;
};
