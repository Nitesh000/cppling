// loops: Again, and again, and again
//
// C++ has three classic loops:
//
//     for (int i = 0; i < 3; ++i) {     // start; go on while this is true; after each round
//         std::cout << i << ' ';        // 0 1 2
//     }
//
//     while (battery > 0) {             // looks first, so it may run zero times
//         --battery;
//     }
//
//     do {                              // looks afterwards, so it runs at least once
//         roll_the_dice();
//     } while (!lucky);
//
// ++i adds one to i, and sum += i is short for sum = sum + i. To build text, start
// with an empty std::string and append: text += "abc". std::to_string(42) turns a
// number into the text "42".
//
// YOUR TASK: write the four functions. Use at least one `for`, one `while` or
// `do`, and in the last function a loop inside a loop.
//
// Check it:  ./cppling check loops
// Stuck?     ./cppling hint loops

#pragma once

#include <string>

// 1 + 2 + 3 + ... + n. For n = 4 that is 10. If n is less than 1, it is 0.
inline int sum_to(int n) {
    // TODO
    return 0;
}

// How many digits does n have? 7 has 1, 1234 has 4 and 0 has 1. n is never negative.
// (n / 10 removes the last digit.)
inline int count_digits(int n) {
    // TODO
    return 0;
}

// The numbers from 1 to n, separated by one space, but
//   "Fizz" for each number that can be divided by 3,
//   "Buzz" for each number that can be divided by 5,
//   "FizzBuzz" when both is true.
// For n = 6: "1 2 Fizz 4 Buzz Fizz", without a space at the end.
inline std::string fizzbuzz(int n) {
    // TODO
    return "";
}

// A triangle of stars: 1 star in the first line, `height` stars in the last one.
// Every line ends with '\n'. For height = 3: "*\n**\n***\n"
inline std::string triangle(int height) {
    // TODO
    return "";
}
