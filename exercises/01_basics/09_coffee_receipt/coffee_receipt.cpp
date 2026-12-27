// coffee_receipt: Checkpoint: the coffee machine
//
// Your first complete program: it reads, calculates and prints. Everything you
// need was in this chapter. Work in small steps and check often. The output of
// the checker shows how far you are.
//
// YOUR TASK: the coffee machine gets three lines of input: the full name of the
// customer, then the number of cups and the price of one cup in euros, then
// the money that was put in, in euros.
//
//     Ada Lovelace
//     3 1.35
//     10
//
// For this input it prints
//
//     Receipt for Ada Lovelace
//     ------------------------
//     3 cups          4.05
//     Paid           10.00
//     Change          5.95
//     ------------------------
//     2 euro: 2
//     1 euro: 1
//     50 cent: 1
//     10 cent: 4
//     5 cent: 1
//
// Rules:
//   - In the three lines with money, the text is 12 characters wide and the
//     amount 8, with 2 digits after the point.
//   - The change is paid with as few coins as possible, biggest coin first.
//     Prices always end in 0 or 5 cents, so 5 cent is the smallest coin.
//   - The program calculates every number. It has to work for other input too.
//
// Check it:  ./cppling check coffee_receipt
// Stuck?     ./cppling hint coffee_receipt

#include <cmath>
#include <format>
#include <iostream>
#include <string>

int main() {
    // TODO: read the name, the number of cups, the price and the money paid
    std::string name{"nobody"};

    std::cout << std::format("Receipt for {}", name) << '\n';
    std::cout << "------------------------" << '\n';
    // TODO: cups, paid and change

    std::cout << "------------------------" << '\n';
    // TODO: turn the change into whole cents, then into coins
}
