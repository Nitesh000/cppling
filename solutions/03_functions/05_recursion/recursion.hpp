// recursion: solution

#pragma once

#include <string>

inline long long power(long long base, int exponent) {
    // With `exponent == 1`, an exponent of 0 jumped over the base case: 0, -1, -2, ...
    // Always look for the smallest possible input and put it into the base case.
    if (exponent == 0) {
        return 1;
    }
    return base * power(base, exponent - 1);
    // Squaring gets there much faster: x to the 10th is (x to the 5th) squared. That
    // takes about 20 calls for an exponent of a million.
}

inline int sum_digits(int n) {
    if (n < 10) {
        return n;
    }
    // The last digit has to be added, otherwise only the first digit survives.
    // Trust the recursion: assume that sum_digits is right for the smaller number,
    // and ask yourself what is missing for this one.
    return sum_digits(n / 10) + n % 10;
}

inline std::string backwards(const std::string& text) {
    if (text.empty()) {
        return "";
    }
    // First the rest, turned around, and the first character behind it.
    return backwards(text.substr(1)) + text[0];
    // This is beautiful but slow, as every call copies the rest of the text. In real
    // code, a loop or std::ranges::reverse is right here. Recursion shines when the
    // data branches: folders within folders, trees, nested brackets.
}
