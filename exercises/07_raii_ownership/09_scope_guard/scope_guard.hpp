// scope_guard: Undo unless all goes well
//
// Destructors clean up even when an exception flies by. Sometimes you want
// that for a single action which doesn't deserve a class of its own, such as
// "undo the first step if the second one fails". A scope guard is an object
// that keeps a function and calls it in its destructor:
//
//     lights_on();
//     ScopeGuard off([] { lights_off(); });
//     rehearse();          // may throw: the lights go off anyway
//
// For an undo you need one thing more. When everything has worked, you tell the
// guard to do nothing. That is called dismissing it.
//
// The order is: do a step, create its guard, do the next step. Then there is no
// moment in which a step is done and nobody is ready to undo it.
//
// YOUR TASK:
//   1. Finish ScopeGuard: its destructor calls the function, except after
//      dismiss(). A guard can't be copied, or the function would run twice.
//   2. transfer moves money in two steps, and the second may throw (see
//      Account). It must be all or nothing: if anything throws, both accounts
//      are as before, and the exception still reaches the caller. Use a
//      ScopeGuard, without try and catch.
//
// Check it:  ./cppling check scope_guard
// Stuck?     ./cppling hint scope_guard

#pragma once

#include <functional>
#include <stdexcept>
#include <utility>

class ScopeGuard {
public:
    explicit ScopeGuard(std::function<void()> action) : action_(std::move(action)) {}

    // TODO: the destructor, no copies

    void dismiss() {
        // TODO
    }

private:
    std::function<void()> action_;
};

// Don't change Account.
struct Account {
    int balance = 0;
    bool frozen = false;

    void withdraw(int amount) {
        if (amount > balance) throw std::runtime_error("not enough money");
        balance -= amount;
    }
    void deposit(int amount) {
        if (frozen) throw std::runtime_error("this account is frozen");
        balance += amount;
    }
};

inline void transfer(Account& from, Account& to, int amount) {
    // TODO: make it all or nothing
    from.withdraw(amount);
    to.deposit(amount);
}
