// float_quiz: Quiz: numbers with holes
//
// A `double` has 64 bits: 1 for the sign, 11 for the exponent, 52 for the digits.
// It works like scientific notation, but in base 2:
//
//     6.5  =  1.101 (binary)  x  2^2
//
// So there are only so many doubles, and between them there are holes. Small
// numbers have small holes, large numbers have large ones. Every result is
// rounded to a number that exists. A `float` has only 23 bits for the digits.
//
// Besides the normal numbers there are infinity, and NaN ("not a number"), the
// result of things like 0.0 / 0.0.
//
// YOUR TASK: answer the questions. The tests calculate the real result and
// compare it with yours.
//
// Check it:  ./cppling check float_quiz
// Stuck?     ./cppling hint float_quiz

#pragma once

enum class Answer { unknown, yes, no };

// 1. Is 0.1 + 0.2 == 0.3?
inline constexpr Answer q1 = Answer::unknown;

// 2. Is 0.5 + 0.25 == 0.75?
inline constexpr Answer q2 = Answer::unknown;

// 3. A game counts its frames in a float. At 16777216.0f (2^24), it adds 1.0f.
//    What is the new value minus 16777216?
inline constexpr double q3 = -1;

// 4. How many steps of one float are there from 1000000.0f to 1000001.0f?
inline constexpr int q4 = -1;

// 5. In double: what is 1e20 + (-1e20 + 3.0)?
inline constexpr double q5 = -1;

// 6. `double x = 0.0 / 0.0;` Is x == x?
inline constexpr Answer q6 = Answer::unknown;

// 7. What is static_cast<int>(-2.7)?
inline constexpr int q7 = -100;

// 8. std::nearbyint uses the normal rounding mode of the processor, "round half to
//    even". What is std::nearbyint(2.5)?
inline constexpr double q8 = -1;
