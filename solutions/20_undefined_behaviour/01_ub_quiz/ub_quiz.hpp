// ub_quiz: solution
#pragma once

enum Answer { Todo, Defined, Undefined };

// Signed overflow is UB. So the compiler may simplify `x + 1 > x` to `true`,
// and an overflow check written like that disappears.
constexpr Answer answer_1 = Undefined;

// Unsigned numbers calculate modulo 2^32. The result is 0.
constexpr Answer answer_2 = Defined;

// The positions are 0 to 31. x86 would give 1, ARM 0: that is why it is UB.
constexpr Answer answer_3 = Undefined;

// The result would be INT_MAX + 1. On x86 this really crashes the program,
// with the misleading message "floating point exception".
constexpr Answer answer_4 = Undefined;

// -4. Since C++20, signed numbers are two's complement, by law.
constexpr Answer answer_5 = Defined;

// One past the end is allowed, all loops with end() live from it.
constexpr Answer answer_6 = Defined;

// But there is nothing to read at that place. And further than one past the end
// a pointer may not go at all, even if you never read it. So `if (p + n > end)`
// is a bad check for a large n. Write `if (n > end - p)`.
constexpr Answer answer_7 = Undefined;

// An uninitialised value. Compilers even give a different value on each read.
constexpr Answer answer_8 = Undefined;

// 44, which is 300 modulo 256. Surprising perhaps, but defined since C++20.
constexpr Answer answer_9 = Defined;

// Too large for the target type: UB. Compare with the limits before converting.
constexpr Answer answer_10 = Undefined;
