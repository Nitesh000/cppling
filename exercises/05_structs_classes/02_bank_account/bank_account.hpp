// bank_account: The bank's promise
//
// Some values must follow a rule at all times: "the balance is never negative".
// Such a rule is called an invariant. When everybody can change the value
// directly, everybody can break the rule. A `class` protects it:
//
//     class Lamp {
//     public:                         // everybody may use this part
//         void press() { on_ = !on_; }
//         bool is_on() const { return on_; }
//
//     private:                        // only the functions of Lamp may use this
//         bool on_ = false;
//     };
//
// Functions inside a class are called member functions or methods. They see the
// members directly. The `_` at the end is a habit of many teams that marks
// private members. (`const` after a method means: it changes nothing. More on
// that soon.)
//
// `struct` and `class` are nearly the same. In a struct everything is public
// unless you say otherwise, in a class everything is private.
//
// YOUR TASK: this bank loses money.
//   1. Nobody outside the class may reach `cents_` any more.
//   2. deposit and withdraw accept only amounts above 0, and an account never
//      goes below 0. When they refuse, they return false and change nothing.
//   3. transfer moves money completely or not at all.
//
// Check it:  ./cppling check bank_account
// Stuck?     ./cppling hint bank_account

#pragma once

class Account {
public:
    int cents_ = 0;

    int balance() const { return cents_; }

    bool deposit(int cents) {
        cents_ += cents;
        return true;
    }

    bool withdraw(int cents) {
        cents_ -= cents;
        return true;
    }
};

// Moves money from one account to the other. Returns false, and changes neither
// account, when that isn't possible.
inline bool transfer(Account& from, Account& to, int cents) {
    from.cents_ -= cents;
    to.cents_ += cents;
    return true;
}
