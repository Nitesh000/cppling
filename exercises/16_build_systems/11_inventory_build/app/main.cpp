#include <iostream>

#include "inventory/report.hpp"
#include "inventory/stock.hpp"

#if __has_include("layout.hpp")
#error "the program can see layout.hpp, a private header in src/"
#endif

#ifndef INVENTORY_VERSION
#error "the definition INVENTORY_VERSION is missing"
#endif

int main() {
    inventory::Stock stock;
    stock.add("lamp", 3, {1999});
    stock.add("chair", 2, {4905});
    std::cout << "inventory " << INVENTORY_VERSION << '\n' << inventory::report(stock);
}
