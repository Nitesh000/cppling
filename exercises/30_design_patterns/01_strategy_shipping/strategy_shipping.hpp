// strategy_shipping: Prices that can be swapped
//
// A shop changes its shipping prices all the time: a flat rate today, a price
// per kilo tomorrow, free shipping in December. If every rule becomes one more
// `if` in the checkout, that function grows for ever.
//
// The STRATEGY pattern pulls the changing part out. The checkout only knows
// "something that turns a parcel into a price". In older books this is an
// abstract class with one virtual function. In modern C++ a function object is
// usually enough:
//
//     using Greeting = std::function<std::string(const std::string&)>;
//     Greeting polite(std::string title) {
//         return [title](const std::string& name) { return title + " " + name; };
//     }
//
// Note that a strategy can contain another strategy. That is how small rules
// become big ones.
//
// YOUR TASK: write the four strategies and the Checkout. All prices are cents.
//
//   flat_rate(c)          always c
//   per_kilo(c)           c for every kilo that was started: 2100 g costs 3 * c
//   free_from(v, other)   0 if the goods are worth v or more, otherwise
//                         whatever `other` says
//   cheapest_of(list)     the lowest price in the list
//
// A Checkout without a usable strategy is a mistake in the program: an empty
// std::function, or an empty list for cheapest_of, throws std::invalid_argument
// right when it is handed over, not later when a customer wants to pay.
//
// Check it:  ./cppling check strategy_shipping
// Stuck?     ./cppling hint strategy_shipping

#pragma once

#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

struct Parcel {
    int grams = 0;
    long goods_value = 0;  // cents
};

using Pricing = std::function<long(const Parcel&)>;

inline Pricing flat_rate(long cents) {
    // TODO
    return [](const Parcel&) { return -1L; };
}

inline Pricing per_kilo(long cents) {
    // TODO
    return [](const Parcel&) { return -1L; };
}

inline Pricing free_from(long goods_value, Pricing otherwise) {
    // TODO
    return [](const Parcel&) { return -1L; };
}

inline Pricing cheapest_of(std::vector<Pricing> options) {
    // TODO
    return [](const Parcel&) { return -1L; };
}

class Checkout {
public:
    explicit Checkout(Pricing pricing) {
        // TODO
    }

    void change_pricing(Pricing pricing) {
        // TODO
    }

    // The goods plus the shipping.
    long total(const Parcel& p) const {
        // TODO
        return 0;
    }

private:
    Pricing pricing_;
};
