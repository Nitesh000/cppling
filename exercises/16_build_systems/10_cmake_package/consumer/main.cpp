#include <iostream>

#include "units/length.hpp"

int main() { std::cout << units::from_feet(1000).value << " metres\n"; }
