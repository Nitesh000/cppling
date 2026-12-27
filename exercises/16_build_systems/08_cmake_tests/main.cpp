#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>

#include "roman.hpp"

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::invalid_argument("usage: roman_cli NUMBER");
        std::cout << to_roman(std::atoi(argv[1])) << '\n';
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
}
