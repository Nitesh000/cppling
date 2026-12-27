#pragma once

#include <map>
#include <stdexcept>
#include <string>

// A shopping cart. Prices are in cents.
class Cart {
public:
    // Adds pieces of a product. Adding a product again raises its quantity, and the
    // newest price counts for all pieces.
    // Throws std::invalid_argument if quantity isn't positive or price is negative.
    void add(const std::string& product, int price, int quantity = 1) {
        if (quantity <= 0) throw std::invalid_argument("quantity must be positive");
        if (price < 0) throw std::invalid_argument("price must not be negative");
        Line& line = lines_[product];
        line.price = price;
        line.quantity += quantity;
    }

    // Removes one piece. When none is left, the product disappears.
    // Throws std::out_of_range if the product isn't in the cart.
    void remove_one(const std::string& product) {
        Line& line = lines_.at(product);
        --line.quantity;
        if (line.quantity == 0) lines_.erase(product);
    }

    // The number of different products.
    int products() const { return static_cast<int>(lines_.size()); }

    // The number of pieces of a product. 0 if it isn't in the cart.
    int quantity(const std::string& product) const {
        const auto it = lines_.find(product);
        return it == lines_.end() ? 0 : it->second.quantity;
    }

    int total() const {
        int sum = 0;
        for (const auto& [name, line] : lines_) sum += line.price * line.quantity;
        return sum;
    }

private:
    struct Line {
        int price = 0;
        int quantity = 0;
    };
    std::map<std::string, Line> lines_;
};
