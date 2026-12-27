// happened_before: Quiz: who knew what?
//
// Three computers exchange three messages: m1, m2 and m3. Time runs to the
// right, and every name below is an event.
//
//     A   a1 ---- a2 (sends m1) ------------------------------ a3 (gets m3)
//
//     B                    b1 (gets m1) ---- b2 (sends m2)
//
//     C   c1 ---- c2 (sends m3) --------------------- c3 (gets m2)
//
// "x happened before y" means: a signal could have travelled from x to y,
// along the lines and with the messages. If there is no such path in either
// direction, x and y are concurrent, whatever a clock on the wall says.
//
// The second half is about majorities. Many systems (etcd, ZooKeeper, Raft)
// go on working as long as more than half of all computers can talk.
//
// YOUR TASK: answer the questions by replacing the wrong constants. Use
// pencil and paper. The tests compute the real answers.
//
// Check it:  ./cppling check happened_before
// Stuck?     ./cppling hint happened_before
#pragma once

enum class Relation { unknown, before, after, concurrent };

// Every computer has a Lamport clock that starts at 0, and every event counts.
// 1: What does C's clock show at c3?
inline constexpr int answer1 = -1;

// 2: What does A's clock show at a3?
inline constexpr int answer2 = -1;

// 3: a1 is ... c3?
inline constexpr Relation answer3 = Relation::unknown;

// 4: a3 is ... c1?
inline constexpr Relation answer4 = Relation::unknown;

// 5: b2 is ... a3?
inline constexpr Relation answer5 = Relation::unknown;

// 6: Event x has a smaller Lamport time than y. Does that prove that x
//    happened before y?
inline constexpr bool answer6 = true;

// 7: How many computers does a cluster need at least, so that it still has a
//    majority of all its computers after 2 of them crash?
inline constexpr int answer7 = -1;

// 8: How many crashes does a cluster of 6 survive?
inline constexpr int answer8 = -1;

// 9: Data is stored on 5 computers. A write waits until 2 of them have it. How
//    many must a read ask at least, so that it always meets a new copy?
inline constexpr int answer9 = -1;
