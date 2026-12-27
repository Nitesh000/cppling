// cas_loop: solution

#pragma once

#include <atomic>

// Replaces the value by f(value) and returns the OLD value. f may be called several times.
template <class T, class F>
T update(std::atomic<T>& a, F f) {
    T old = a.load();
    // f(old) is computed anew in each round, from the value that the failed attempt has put into `old`. So f should be cheap
    // and have no side effects.
    while (!a.compare_exchange_weak(old, f(old))) {
    }
    return old;
}

// Makes sure that `highest` is at least `value`. Doesn't write anything if it is already.
inline void raise_to(std::atomic<int>& highest, int value) {
    int now = highest.load();
    // The condition is checked again after each failure: perhaps somebody else has raised it far enough. C++26 has fetch_max.
    while (now < value && !highest.compare_exchange_weak(now, value)) {
    }
}

// Takes `wanted` tickets if there are that many. Otherwise takes nothing and returns false. `left` must never be negative,
// not even for a moment, because others are looking at it.
inline bool take_tickets(std::atomic<int>& left, int wanted) {
    // Tempting: fetch_sub first, and give the tickets back if the result was negative. But for a moment there are too few,
    // and another customer who wanted just one is sent away for no reason.
    int now = left.load();
    while (now >= wanted)
        if (left.compare_exchange_weak(now, now - wanted)) return true;
    return false;
}

// This is called lock-free: whenever one thread fails, another one has succeeded, so the program as a whole always moves on,
// even if the system puts one thread to sleep in the middle. It doesn't mean fast. With many threads fighting for the same
// number, a mutex can be better, because the losers sleep instead of trying again.
