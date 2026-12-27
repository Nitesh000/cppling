// happened_before: solution
#pragma once

enum class Relation { unknown, before, after, concurrent };

// Every computer has a Lamport clock that starts at 0, and every event counts.
// 1: What does C's clock show at c3?
// a1=1, a2=2, b1=3, b2=4, and c3 = max(2, 4) + 1.
inline constexpr int answer1 = 5;

// 2: What does A's clock show at a3?
// Both A and the message are at 2.
inline constexpr int answer2 = 3;

// 3: a1 is ... c3?
// The path is a1, a2, m1, b1, b2, m2, c3. Cause and effect pass through B.
inline constexpr Relation answer3 = Relation::before;

// 4: a3 is ... c1?
inline constexpr Relation answer4 = Relation::after;

// 5: b2 is ... a3?
// Their Lamport times are 4 and 3, and still neither could know of the other.
inline constexpr Relation answer5 = Relation::concurrent;

// 6: Event x has a smaller Lamport time than y. Does that prove that x
//    happened before y?
// No: a3 (3) and b2 (4) are the counterexample. Only the reverse holds.
inline constexpr bool answer6 = false;

// 7: How many computers does a cluster need at least, so that it still has a
//    majority of all its computers after 2 of them crash?
// 3 of 5. With 4 computers, the remaining 2 are only half.
inline constexpr int answer7 = 5;

// 8: How many crashes does a cluster of 6 survive?
// A majority of 6 is 4, so 2. That is no better than 5 computers, which is
// why real clusters have an odd size.
inline constexpr int answer8 = 2;

// 9: Data is stored on 5 computers. A write waits until 2 of them have it. How
//    many must a read ask at least, so that it always meets a new copy?
// R + W > N: 4 + 2 > 5. Whichever 4 you ask, one of them is among the 2.
inline constexpr int answer9 = 4;
