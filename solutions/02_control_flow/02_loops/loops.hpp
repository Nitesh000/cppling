// loops: solution

#pragma once

#include <string>

inline int sum_to(int n) {
    // A `for` is the natural choice when you know where to start and stop. With
    // n < 1 the condition is false at once, so that case needs no extra code.
    // (There is also a formula, n * (n + 1) / 2, which needs no loop at all.)
    int sum{0};
    for (int i = 1; i <= n; ++i) {
        sum += i;
    }
    return sum;
}

inline int count_digits(int n) {
    // We don't know in advance how many rounds we need, so no `for`. And `do`
    // instead of `while`, because even 0 has one digit: the first round always
    // counts.
    int digits{0};
    do {
        ++digits;
        n /= 10;
    } while (n > 0);
    return digits;
}

inline std::string fizzbuzz(int n) {
    std::string text;
    for (int i = 1; i <= n; ++i) {
        // Writing the separator *before* every item except the first one is a
        // common trick. It avoids a space at the end.
        if (i > 1) {
            text += ' ';
        }
        // The most special case first. After `i % 3 == 0` it would never be reached.
        if (i % 15 == 0) {
            text += "FizzBuzz";
        } else if (i % 3 == 0) {
            text += "Fizz";
        } else if (i % 5 == 0) {
            text += "Buzz";
        } else {
            text += std::to_string(i);
        }
    }
    return text;
}

inline std::string triangle(int height) {
    std::string text;
    for (int line = 1; line <= height; ++line) {
        // The inner loop runs completely in each round of the outer one, and it
        // may use the outer variable: line 3 gets 3 stars.
        for (int star = 0; star < line; ++star) {
            text += '*';
        }
        text += '\n';
    }
    return text;
    // std::string(line, '*') creates `line` stars without an inner loop.
}
