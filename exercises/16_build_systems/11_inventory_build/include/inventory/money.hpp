#include <string>

namespace inventory {

struct Money {
    long cents = 0;
};

std::string to_string(Money m) {
    std::string rest = std::to_string(m.cents % 100);
    return std::to_string(m.cents / 100) + (rest.size() < 2 ? ".0" : ".") + rest;
}

}  // namespace inventory
