// fallthrough: Bug hunt: the greedy vending machine
//
// `switch` jumps to the case that matches and runs from there. It doesn't stop
// at the next case! Something has to end it: `break` leaves the switch, and
// `return` leaves the whole function.
//
//     switch (key) {
//         case 'w': y = y + 1; break;
//         case 's': y = y - 1; break;
//         default:  std::cout << "unknown key";
//     }
//
// Without a break, the program falls through into the next case. Once in a while
// you want exactly that. Then write [[fallthrough]]; in the place of the
// break, so that readers and the compiler know you mean it.
//
// YOUR TASK: customers complain about both functions. Read the rules, find
// the bugs and repair them. Keep the switches.
//
// Check it:  ./cppling check fallthrough
// Stuck?     ./cppling hint fallthrough

#pragma once

#include <string>

// What a button costs, in cents. Small and capital letters are the same button.
//   a: water 100    b: juice 180    c: coffee 220    anything else: 0
inline int price(char button) {
    int cents{0};
    switch (button) {
        case 'a':
        case 'A': cents = 100;
        case 'b': break;
        case 'B': cents = 180;
        case 'c':
        case 'C': cents = 220;
        default: cents = 0;
    }
    return cents;
}

// What a loyalty card includes. Each level also gets everything below it:
//   3: "free coffee, 10% off, newsletter"
//   2: "10% off, newsletter"
//   1: "newsletter"
//   anything else: "nothing"
inline std::string benefits(int level) {
    std::string text;
    switch (level) {
        case 3: text += "free coffee, "; break;
        case 2: text += "10% off, "; break;
        case 1: text += "newsletter";
        default: text = "nothing";
    }
    return text;
}
