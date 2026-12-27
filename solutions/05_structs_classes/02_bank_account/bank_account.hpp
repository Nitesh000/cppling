// bank_account: solution

#pragma once

class Account {
public:
    int balance() const { return cents_; }

    bool deposit(int cents) {
        // Check first, change afterwards. A method that changes something and
        // then finds out that it shouldn't have is much harder to get right.
        if (cents <= 0) return false;
        cents_ += cents;
        return true;
    }

    bool withdraw(int cents) {
        if (cents <= 0 || cents > cents_) return false;
        cents_ -= cents;
        return true;
    }

private:
    // Only the two methods above write to this. If the balance is ever wrong,
    // there are ten lines to search instead of the whole program. That is the
    // real gain of `private`.
    int cents_ = 0;
};

inline bool transfer(Account& from, Account& to, int cents) {
    // withdraw already checks everything, so we don't repeat its rules here.
    // Only when the money has left one account does it arrive in the other.
    if (!from.withdraw(cents)) return false;
    to.deposit(cents);
    return true;
}

// When to use which? The usual advice (C++ Core Guidelines, C.2): a class when
// there is an invariant, a struct when the members can change independently.
