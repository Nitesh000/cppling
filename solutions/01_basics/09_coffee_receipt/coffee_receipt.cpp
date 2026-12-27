// coffee_receipt: solution

#include <cmath>
#include <format>
#include <iostream>
#include <string>

int main() {
    std::string name;
    std::getline(std::cin, name);  // the whole line, because names have spaces

    int cups{0};
    double price{0.0};
    double paid{0.0};
    // One statement can read several values. `>>` doesn't care whether spaces or
    // newlines are between them.
    std::cin >> cups >> price >> paid;

    const double total = cups * price;  // int * double is a double
    const double change = paid - total;

    std::cout << std::format("Receipt for {}", name) << '\n';
    std::cout << "------------------------" << '\n';

    // One pattern for "3 cups", because the 12 characters are for the whole
    // text. So we build the text first and put it into the column afterwards.
    std::cout << std::format("{:12}{:8.2f}", std::format("{} cups", cups), total) << '\n';
    std::cout << std::format("{:12}{:8.2f}", "Paid", paid) << '\n';
    std::cout << std::format("{:12}{:8.2f}", "Change", change) << '\n';
    std::cout << "------------------------" << '\n';

    // From here on we use whole cents: / and % are exact for int. Rounding
    // matters, because change * 100 is really 594.9999999999999 here, and
    // cutting it off would steal a cent, and with it the last coin.
    int cents = static_cast<int>(std::lround(change * 100));

    // The same two steps for each coin: how many fit, and what is left?
    // With a loop, from the next chapter, this would be shorter.
    std::cout << "2 euro: " << cents / 200 << '\n';
    cents = cents % 200;
    std::cout << "1 euro: " << cents / 100 << '\n';
    cents = cents % 100;
    std::cout << "50 cent: " << cents / 50 << '\n';
    cents = cents % 50;
    std::cout << "10 cent: " << cents / 10 << '\n';
    cents = cents % 10;
    std::cout << "5 cent: " << cents / 5 << '\n';
}
