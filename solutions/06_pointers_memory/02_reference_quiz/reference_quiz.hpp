// reference_quiz: solution

#pragma once

// 1: p leads to b when the 9 is written. a was never touched.
inline constexpr int answer1 = 1;

// 2: `r = b` copies the 2 into a. After that a and b have nothing to do with
// each other, so the 5 doesn't matter.
inline constexpr int answer2 = 2;

// 3: p and q lead to the same variable. It becomes 7, and then 8.
inline constexpr int answer3 = 8;

// 4: `*p = 4` reaches a. `p = nullptr` changes only the parameter, which is a
// copy of the address and disappears when the function ends.
inline constexpr int answer4 = 4;

// 5: grow gets a copy of the number. Even with a pointer in the game, passing
// `*p` passes only a value.
inline constexpr int answer5 = 3;

// 6: `*p = *p + 1` changes the element v[0], then `p = p + 1` moves on to v[1].
inline constexpr int answer6 = 5;

// 7: pp leads to p itself, so `*pp = &b` redirects p. Then b becomes 10, and
// 1 + 10 is 11. You will meet int** mostly in C libraries.
inline constexpr int answer7 = 11;
