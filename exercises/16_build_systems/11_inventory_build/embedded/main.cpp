#include <iostream>

#include "inventory/stock.hpp"

#ifdef INVENTORY_VERSION
#error "INVENTORY_VERSION belongs to the program inventory_cli, not to users of the library"
#endif

int main() {
    inventory::Stock stock;
    stock.add("crate", 1, {250});
    std::cout << inventory::to_string(stock.value()) << '\n';
}
