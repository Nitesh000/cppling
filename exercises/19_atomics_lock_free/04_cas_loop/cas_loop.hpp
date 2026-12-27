// cas_loop: Try, and try again
//
// fetch_add adds. But what if you want to multiply, or take the larger of two values, or subtract only if enough is left?
// There is one operation from which you can build all others, compare-and-swap, "CAS":
//
//     a.compare_exchange_weak(expected, desired)
//
//     If a == expected:  a = desired, returns true.
//     Otherwise:         expected = a, returns false.         All of it in one indivisible step.
//
// It says: "change it, but only if nobody else was faster". And if somebody was, compute again from the new value:
//
//     long old = a.load();
//     while (!a.compare_exchange_weak(old, old * 2)) {}        // doubles a. A failure has updated `old` for us
//
// The weak version may fail for no reason, which is fine in a loop and faster on some processors.
//
// Below, load() and store() are atomic, so ThreadSanitizer has nothing to complain about. Still, whatever another
// thread writes between the two is lost.
//
// YOUR TASK: turn the three functions into CAS loops.
//
// Check it:  ./cppling check cas_loop
// Stuck?     ./cppling hint cas_loop

#pragma once

#include <atomic>

// Replaces the value by f(value) and returns the OLD value. f may be called several times.
template <class T, class F>
T update(std::atomic<T>& a, F f) {
    T old = a.load();
    a.store(f(old));
    return old;
}

// Makes sure that `highest` is at least `value`. Doesn't write anything if it is already.
inline void raise_to(std::atomic<int>& highest, int value) {
    if (highest.load() < value) highest.store(value);
}

// Takes `wanted` tickets if there are that many. Otherwise takes nothing and returns false. `left` must never be negative,
// not even for a moment, because others are looking at it.
inline bool take_tickets(std::atomic<int>& left, int wanted) {
    int now = left.load();
    if (now < wanted) return false;
    left.store(now - wanted);
    return true;
}
