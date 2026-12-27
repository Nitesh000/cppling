// strategy_shipping: solution

#pragma once

#include <algorithm>
#include <functional>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

struct Parcel {
    int grams = 0;
    long goods_value = 0;  // cents
};

using Pricing = std::function<long(const Parcel&)>;

// One place that knows what "usable" means. Failing where the mistake is made
// gives a stack trace that points at the guilty code. An empty std::function
// that is called later only throws std::bad_function_call, far away from it.
inline Pricing require(Pricing p) {
    if (!p) throw std::invalid_argument("a pricing strategy is missing");
    return p;
}

inline Pricing flat_rate(long cents) {
    return [cents](const Parcel&) { return cents; };
}

inline Pricing per_kilo(long cents) {
    // Integer division rounds down. Adding 999 first makes it round up,
    // without a detour through floating point.
    return [cents](const Parcel& p) { return (p.grams + 999) / 1000 * cents; };
}

inline Pricing free_from(long goods_value, Pricing otherwise) {
    // The lambda owns its copy of the inner strategy. Capturing a parameter by
    // reference would leave it dangling as soon as this function returns.
    return [goods_value, other = require(std::move(otherwise))](const Parcel& p) {
        return p.goods_value >= goods_value ? 0L : other(p);
    };
}

inline Pricing cheapest_of(std::vector<Pricing> options) {
    if (options.empty()) throw std::invalid_argument("cheapest_of needs at least one strategy");
    for (auto& o : options) require(o);
    return [options = std::move(options)](const Parcel& p) {
        long best = std::numeric_limits<long>::max();
        for (auto& price : options) best = std::min(best, price(p));
        return best;
    };
}

// Alternatives: an abstract class is nicer when a strategy has several
// functions or a name to show. A template parameter (see policy_queue) is
// faster, but then the choice can't be made while the program runs.
class Checkout {
public:
    explicit Checkout(Pricing pricing) : pricing_(require(std::move(pricing))) {}

    // `require` throws before the assignment, so the old strategy survives.
    void change_pricing(Pricing pricing) { pricing_ = require(std::move(pricing)); }

    long total(const Parcel& p) const { return p.goods_value + pricing_(p); }

private:
    Pricing pricing_;
};
