// bank_deadlock: solution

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
    // The same account twice would mean locking one mutex twice. scoped_lock doesn't check for that either.
    if (&from == &to) return balance_of(from) >= amount;

    // scoped_lock takes several mutexes with an algorithm that can't deadlock, whatever the order of the arguments.
    // The classic alternative: everybody locks in one agreed order, for example by account number. Large systems
    // often do that, and write the order ("lock hierarchy") down.
    std::scoped_lock lock(from.mutex, to.mutex);
    if (from.balance < amount) return false;
    from.balance -= amount;
    to.balance += amount;
    return true;
}

// Takes all the money out and returns how much it was.
inline long empty_account(Account& account) {
    // We hold the lock already, so read the balance directly. Don't unlock between reading and writing: a deposit
    // in between would vanish. std::recursive_mutex would work too, but it mostly hides unclear responsibilities.
    // A common convention: functions that expect the lock to be held are private and end in _locked or _unlocked.
    std::lock_guard lock(account.mutex);
    long all = account.balance;
    account.balance = 0;
    return all;
}
