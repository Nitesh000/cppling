// printing: solution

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

    // In the header all three values are text, so the right-hand columns need >.
    std::cout << std::format("{:10}|{:>5}|{:>8}", "Item", "Qty", "Price") << '\n';

    // Numbers go to the right on their own. The compiler checks the pattern
    // against the values: {:.2f} for a std::string wouldn't compile. The older
    // printf from C has no such safety, and the stream way (std::setw,
    // std::setprecision from <iomanip>) works but is much longer.
    std::cout << std::format("{:10}|{:5}|{:8.2f}", first_item, first_quantity, first_price) << '\n';
    std::cout << std::format("{:10}|{:5}|{:8.2f}", second_item, second_quantity, second_price) << '\n';

    // C++23 also has std::println("Order no. {:04}", order), which formats and
    // prints in one step. Compilers are still catching up, so this course
    // uses std::format with std::cout.
    std::cout << std::format("Order no. {:04}", order) << '\n';
}
