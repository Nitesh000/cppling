// memory_order_quiz: Quiz: what the other thread sees
//
// Here is the uncomfortable truth: your program does not run in the order in which you wrote it. The compiler moves
// instructions, and the processor keeps writes in a buffer for a while. In a single thread you never notice. Another
// thread can. Each atomic operation has a memory order, which says how much moving is allowed around it:
//
//     relaxed    Only this one operation is indivisible. Everything around it may move.
//     release    For a store. Whatever I wrote BEFORE it can't move behind it. "The parcel is packed, here it is."
//     acquire    For a load. Whatever I read AFTER it can't move before it. "I got the parcel, now I open it."
//     seq_cst    The default. Also: all seq_cst operations have one single order that all threads agree on.
//
// If an acquire load sees the value of a release store, then the reader sees everything the writer did before it.
//
// YOUR TASK: x, y, data and ready are std::atomic<int> and start at 0. Decide whether the outcome is Possible or
// Impossible according to the rules of C++ (not only on your own computer). Then replace -1 in the last two questions.
//
// Check it:  ./cppling check memory_order_quiz
// Stuck?     ./cppling hint memory_order_quiz

#pragma once

enum class Answer { Unknown, Possible, Impossible };

//     thread 1                        thread 2
//     data.store(42, A);              int r1 = ready.load(C);
//     ready.store(1, B);              int r2 = data.load(relaxed);
//
// Can thread 2 end with r1 == 1 and r2 == 0? It sees the flag, but not the data.

// 1.  A = relaxed, B = relaxed, C = relaxed
inline constexpr Answer question_1 = Answer::Unknown;

// 2.  A = relaxed, B = release, C = acquire
inline constexpr Answer question_2 = Answer::Unknown;

// 3.  A = relaxed, B = release, C = relaxed
inline constexpr Answer question_3 = Answer::Unknown;

//     thread 1                        thread 2
//     x.store(1, S);                  y.store(1, S);
//     int r1 = y.load(L);             int r2 = x.load(L);
//
// Can it end with r1 == 0 and r2 == 0? Neither thread sees the store of the other one.

// 4.  S = relaxed, L = relaxed
inline constexpr Answer question_4 = Answer::Unknown;

// 5.  S = release, L = acquire
inline constexpr Answer question_5 = Answer::Unknown;

// 6.  S = seq_cst, L = seq_cst
inline constexpr Answer question_6 = Answer::Unknown;

// 7.  Two threads each run  n.fetch_add(1, std::memory_order_relaxed)  1000 times. n starts at 0. What is n at the end,
//     after both have been joined?
inline constexpr int question_7 = -1;

// 8.  std::atomic<int> v = 5;
//     int expected = 4;
//     bool ok = v.compare_exchange_strong(expected, 9);
//     int answer = v * 10 + expected + (ok ? 100 : 0);
inline constexpr int question_8 = -1;
