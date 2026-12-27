// ub_quiz: Quiz: defined or undefined?
//
// Some mistakes have no defined result in C++. The standard calls this
// "undefined behaviour" (UB): anything may happen. A crash would be the lucky
// case. Often the program seems to work, until the day you switch on the
// optimiser, because the compiler assumes that UB never happens.
//
// Other things only look dangerous and are perfectly fine.
//
// A trick to find out: at compile time, UB is forbidden. A `constexpr` variable
// whose calculation has UB doesn't compile. The tests ask your compiler that way:
//
//     constexpr int zero = 0;
//     constexpr int a = 7 / zero;     // error: not a constant expression
//
// YOUR TASK: for each line, write Defined or Undefined. An int has 32 bits here.
// Think first, then check. Guessing works too, but you learn less.
//
// Check it:  ./cppling check ub_quiz
// Stuck?     ./cppling hint ub_quiz
#pragma once

enum Answer { Todo, Defined, Undefined };

// 1. int x = INT_MAX;       x + 1
constexpr Answer answer_1 = Todo;

// 2. unsigned x = UINT_MAX; x + 1
constexpr Answer answer_2 = Todo;

// 3. int bits = 32;         1 << bits
constexpr Answer answer_3 = Todo;

// 4. int x = INT_MIN;       x / -1
constexpr Answer answer_4 = Todo;

// 5. int x = -8;            x >> 1
constexpr Answer answer_5 = Todo;

// 6. int a[3] = {1, 2, 3};  int* p = a + 3;   (p is only compared, never read)
constexpr Answer answer_6 = Todo;

// 7. int a[3] = {1, 2, 3};  int* p = a + 3;   *p
constexpr Answer answer_7 = Todo;

// 8. int x;                 return x;
constexpr Answer answer_8 = Todo;

// 9. int x = 300;           static_cast<signed char>(x)
constexpr Answer answer_9 = Todo;

// 10. double x = 1e20;      static_cast<int>(x)
constexpr Answer answer_10 = Todo;
