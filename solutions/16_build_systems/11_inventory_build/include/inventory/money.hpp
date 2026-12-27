// inventory_build: solution, part 2

// Two mistakes were in here. Without this line, a .cpp file that got the header
// twice defined Money twice (a compiler error).
#pragma once

#include <string>

namespace inventory {

struct Money {
    long cents = 0;
};

// And without `inline`, stock.o, report.o and main.o each contained this
// function (a linker error). Moving it to src/money.cpp is just as good.
inline std::string to_string(Money m) {
    std::string rest = std::to_string(m.cents % 100);
    return std::to_string(m.cents / 100) + (rest.size() < 2 ? ".0" : ".") + rest;
}

}  // namespace inventory
