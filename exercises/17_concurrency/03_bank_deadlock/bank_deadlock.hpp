// bank_deadlock: Bug hunt: after you, no, after you
//
// A deadlock: two threads each hold something the other one needs, and both wait for ever.
//
//     thread 1:  locks A ............ wants B
//     thread 2:  locks B ............ wants A
//
// A thread can even deadlock with itself: a std::mutex must not be locked again by the thread that holds it.
//
// Deadlocks are nasty because they need unlucky timing. The program works in all your tests and hangs once a
// month in production. ThreadSanitizer helps: it remembers in which order mutexes are locked, and reports
// "lock-order-inversion" as soon as it sees both orders, even when nothing hung this time.
//
// YOUR TASK: find the three ways in which this bank can hang, and repair them. Every access to a balance
// must still be protected by the mutex of its account.
//
// Check it:  ./cppling check bank_deadlock
// Stuck?     ./cppling hint bank_deadlock

#pragma once

#include <mutex>

struct Account {
    explicit Account(long start) : balance(start) {}

    std::mutex mutex;
    long balance;  // in cents, protected by mutex
};

inline long balance_of(Account& account) {
    std::lock_guard lock(account.mutex);
    return account.balance;
}

// Moves money. Returns false, and changes nothing, when there isn't enough.
inline bool transfer(Account& from, Account& to, long amount) {
    std::lock_guard lock_from(from.mutex);
    std::lock_guard lock_to(to.mutex);
    if (from.balance < amount) return false;
    from.balance -= amount;
    to.balance += amount;
    return true;
}

// Takes all the money out and returns how much it was.
inline long empty_account(Account& account) {
    std::lock_guard lock(account.mutex);
    long all = balance_of(account);
    account.balance = 0;
    return all;
}
