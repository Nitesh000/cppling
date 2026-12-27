#include <iostream>

#include "config.hpp"

int main() {
    std::cout << "shop " << SHOP_VERSION << ", prices in " << SHOP_CURRENCY;
#ifdef SHOP_LOYALTY
    std::cout << ", loyalty points: on";
#else
    std::cout << ", loyalty points: off";
#endif
#ifdef NDEBUG
    std::cout << ", asserts: off";
#else
    std::cout << ", asserts: on";
#endif
    std::cout << '\n';
}
