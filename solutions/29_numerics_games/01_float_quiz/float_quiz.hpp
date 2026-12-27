// float_quiz: solution

#pragma once

enum class Answer { unknown, yes, no };

// 1. Is 0.1 + 0.2 == 0.3?
// None of the three has an exact form in base 2, just as 1/3 has none in base 10.
// The left side gives 0.30000000000000004.
inline constexpr Answer q1 = Answer::no;

// 2. Is 0.5 + 0.25 == 0.75?
// Sums of powers of two are exact. Floats are not "a bit random": the rules are
// strict, and results are the same every time.
inline constexpr Answer q2 = Answer::yes;

// 3. A game counts its frames in a float. At 16777216.0f (2^24), it adds 1.0f.
//    What is the new value minus 16777216?
// From 2^24 on, the holes between floats are 2 wide. 16777217 doesn't exist, and
// the sum is rounded back. The counter stands still for ever. Count in integers!
inline constexpr double q3 = 0;

// 4. How many steps of one float are there from 1000000.0f to 1000001.0f?
// 1000000 is between 2^19 and 2^20. With 23 bits for the digits, the step is
// 2^(19-23) = 1/16. That's why things shake in big game worlds: at 1000 km from
// the origin, positions in metres jump by 6 cm.
inline constexpr int q4 = 16;

// 5. In double: what is 1e20 + (-1e20 + 3.0)?
// 3.0 is far smaller than the hole at 1e20, so it vanishes. The other order,
// (1e20 + -1e20) + 3.0, gives 3. Addition is not associative, which is also why
// the compiler may not reorder your sums without -ffast-math.
inline constexpr double q5 = 0;

// 6. `double x = 0.0 / 0.0;` Is x == x?
// NaN is not equal to anything, itself included. All comparisons with it are
// false, so sorting a list that contains NaN is undefined behaviour. Use
// std::isnan.
inline constexpr Answer q6 = Answer::no;

// 7. What is static_cast<int>(-2.7)?
// The cast cuts off the digits, towards zero. For a grid you want std::floor,
// which gives -3. Otherwise the cells -1 and 0 melt into one.
inline constexpr int q7 = -2;

// 8. std::nearbyint uses the normal rounding mode of the processor, "round half to
//    even". What is std::nearbyint(2.5)?
// Ties go to the even neighbour, so that errors cancel out over many roundings.
// std::round(2.5) is 3: it always goes away from zero.
inline constexpr double q8 = 2;
