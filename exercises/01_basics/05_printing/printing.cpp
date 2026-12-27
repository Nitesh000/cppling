// printing: Neat tables with std::format
//
// std::format builds text from a pattern. Each {} is replaced by the next value:
//
//     std::format("{} is {} years old", name, age)
//
// After a colon you say how the value should look:
//
//     {:6}      at least 6 characters wide (text goes left, numbers go right)
//     {:<6}     left      {:>6}  right      {:^6}  in the middle
//     {:.3f}    a double with 3 digits after the point
//     {:9.3f}   the same, 9 characters wide in total
//     {:06}     6 wide, filled with zeros instead of spaces
//
// It returns a std::string, which you can print with std::cout.
//
// YOUR TASK: print the rest of the table with std::format and the variables
// below. Don't count spaces by hand. The first column is 10 wide, the quantity
// 5 wide, the price 8 wide with 2 digits after the point, and the order number
// always has 4 digits:
//
//     Item      |  Qty|   Price
//     Tea       |    3|    2.50
//     Croissant |   12|    1.95
//     Order no. 0042
//
// Check it:  ./cppling check printing
// Stuck?     ./cppling hint printing

#include <format>
#include <iostream>
#include <string>

int main() {
    const std::string first_item{"Tea"};
    const int first_quantity{3};
    const double first_price{2.5};

    const std::string second_item{"Croissant"};
    const int second_quantity{12};
    const double second_price{1.95};

    const int order{42};

    std::cout << std::format("{:10}|{:>5}|{:>8}", "Item", "Qty", "Price") << '\n';
    std::cout << std::format("{}|{}|{}", first_item, first_quantity, first_price) << '\n';
    // TODO: the second item

    std::cout << "Order no. " << order << '\n';
}
