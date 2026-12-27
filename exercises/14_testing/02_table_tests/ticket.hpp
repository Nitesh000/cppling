#pragma once

#include <algorithm>

enum class Day { weekday, weekend };

// The price of a cinema ticket in cents.
//
//     up to 5 years         free, always
//     6 to 17 years         700
//     18 to 64 years        1200
//     from 65 years         900
//
// At the weekend a ticket costs 200 more, except when it is free. Members get
// 300 off, but nobody pays less than 500 (except when it is free).
inline int ticket_price(int age, Day day, bool member) {
    if (age <= 5) return 0;
    int price = 1200;
    if (age <= 17) price = 700;
    if (age >= 65) price = 900;
    if (day == Day::weekend) price += 200;
    if (member) price -= 300;
    return std::max(price, 500);
}
