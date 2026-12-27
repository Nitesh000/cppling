// include_guards: solution, part 3

// `#pragma once` isn't in the C++ standard, but every compiler you will meet
// knows it. The classic form below is the portable one. Its name must be
// unique in the whole program, or one header silently hides another: that is
// why many teams put the project and the path into it.
#ifndef CPPLING_SHOP_MONEY_HPP
#define CPPLING_SHOP_MONEY_HPP

#include <string>

struct Money {
    int cents = 0;
};

std::string to_text(Money m);

#endif
