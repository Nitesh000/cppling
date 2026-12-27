// quiz_types: solution

#pragma once

// 1. 5 fits into 17 three times. The rest (2) is thrown away.
inline constexpr int answer1{3};

// 2. The trap: 17 / 5 is calculated first, with whole numbers. Only the finished
// 3 is turned into 3.0. The type on the left never changes the calculation.
inline constexpr double answer2{3.0};

// 3. One double is enough to make the whole division a double division.
inline constexpr double answer3{3.4};

// 4. 1 / 2 is 0, and 0 * 10 stays 0.
inline constexpr int answer4{0};

// 5. 10 * 1 is 10, and 10 / 2 is 5. With whole numbers, multiply first.
inline constexpr int answer5{5};

// 6. C++ cuts, it doesn't round. `int f{7.99};` wouldn't even compile, which is a
// good reason to prefer braces.
inline constexpr int answer6{7};

// 7. -17 / 5 is -3 (cut towards zero), and -3 * 5 is -15, so -2 is missing.
// Python would say 3 here. Remember this when a number can be negative.
inline constexpr int answer7{-2};

// 8. The letters are stored one after the other. 'b' - 'a' is a handy way to turn
// a letter into its position: a is 0, b is 1.
inline constexpr int answer8{1};

// 9. 1 + 1 + 0. Useful for counting how many conditions are true.
inline constexpr int answer9{2};

// 10. `auto j = 3` makes j an int, for ever. 3.9 is cut to 3 on each line, so
// nothing ever changes.
inline constexpr int answer10{3};
