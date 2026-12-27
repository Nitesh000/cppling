// scope_guard: solution

#pragma once

#include <functional>
#include <stdexcept>
#include <utility>

class ScopeGuard {
public:
    explicit ScopeGuard(std::function<void()> action) : action_(std::move(action)) {}

    // The action must not throw: an exception from a destructor ends the
    // program. Undo steps should be things that can't fail.
    ~ScopeGuard() {
        if (action_) action_();
    }

    ScopeGuard(const ScopeGuard&) = delete;
    ScopeGuard& operator=(const ScopeGuard&) = delete;

    // An empty std::function needs no extra flag. `bool active_` works too.
    void dismiss() { action_ = nullptr; }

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
    from.withdraw(amount);  // if this throws, nothing has happened yet
    ScopeGuard undo([&] { from.balance += amount; });
    to.deposit(amount);     // if this throws, undo runs on the way out
    undo.dismiss();         // both steps worked: commit
}

// Libraries such as Boost.Scope, GSL (gsl::finally) and Abseil (absl::Cleanup)
// offer the same thing. They store the lambda itself with a template parameter,
// so there is no std::function and no chance of an allocation. You'll be able to
// write that version after the chapter about templates.
//
// If you need the same guard in several places, make it a proper class. For a
// single place a guard keeps the undo next to the step it belongs to.
