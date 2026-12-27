#include "roman.hpp"

#include <stdexcept>
#include <utility>

std::string to_roman(int n) {
    if (n < 1 || n > 3999) throw std::out_of_range("roman numbers go from 1 to 3999");
    static constexpr std::pair<int, const char*> digits[] = {
        {1000, "M"}, {900, "CM"}, {500, "D"}, {400, "CD"}, {100, "C"}, {90, "XC"}, {50, "L"},
        {40, "XL"},  {10, "X"},   {9, "IX"},  {5, "V"},    {4, "IV"},  {1, "I"}};
    std::string out;
    for (auto [value, text] : digits)
        for (; n >= value; n -= value) out += text;
    return out;
}
