// memory_order_quiz: solution

#pragma once

enum class Answer { Unknown, Possible, Impossible };

// Nothing connects the two stores, so they may become visible in the other order. This is the classic bug: on x86 it seems
// to work, because that processor doesn't swap stores. On ARM (phones, Macs, many servers) it fails now and then. And the
// compiler may swap them anywhere.
inline constexpr Answer question_1 = Answer::Possible;

// Release and acquire form a pair. Once the flag is seen, the data is there. This is the pattern to remember.
inline constexpr Answer question_2 = Answer::Impossible;

// Half a pair is no pair. The reader may load `data` early, before it looks at the flag.
inline constexpr Answer question_3 = Answer::Possible;

// The stores can still be waiting in the store buffers when the loads run. This one happens even on x86.
inline constexpr Answer question_4 = Answer::Possible;

// Surprise: release/acquire doesn't help. Release keeps earlier things before the store, acquire keeps later things behind
// the load. Nothing forbids a store followed by a load of ANOTHER variable to swap.
inline constexpr Answer question_5 = Answer::Possible;

// With seq_cst there is one order of all four operations. Whichever store comes first in it, the other thread's load is
// later, so it sees that store. This is what the default buys you, and why it is the default. Go weaker only if you can
// explain why it is correct, and if a measurement shows that it matters.
inline constexpr Answer question_6 = Answer::Impossible;

// Relaxed is about the order of DIFFERENT operations. Each fetch_add is still indivisible, so no count gets lost. And join()
// makes everything the threads did visible.
inline constexpr int question_7 = 2000;

// v is 5, not 4, so nothing is exchanged, and `expected` receives the current value: 5 * 10 + 5. That is handy in loops, as
// you will see soon.
inline constexpr int question_8 = 55;
