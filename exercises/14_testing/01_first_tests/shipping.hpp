#pragma once

#include <stdexcept>

// What the customer pays for shipping, in cents. `basket` is the value of the
// basket in cents.
//
//     below 20.00 euros             4.99
//     from  20.00 to 49.99 euros    2.99
//     from  50.00 euros             free
//
// A negative basket is a mistake of the caller: throws std::invalid_argument.
inline int shipping_cost(int basket) {
    if (basket < 0) throw std::invalid_argument("negative basket");
    if (basket >= 5000) return 0;
    if (basket >= 2000) return 299;
    return 499;
}
