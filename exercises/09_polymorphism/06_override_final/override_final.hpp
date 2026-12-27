// override_final: Nearly the same function
//
// To replace a virtual function, name, parameters and `const` must match
// exactly. If something differs, you have written a NEW function, and the old one
// is still called. Nobody complains, unless you write `override`:
//
//     struct Clock           { virtual int hour() const; };
//     struct Alarm : Clock   { int hour() override; };
//                                  // error: marked 'override', but does not
//                                  // override. The const is missing!
//
// The second keyword, `final`, closes a door: `class Alarm final : public Clock`
// means that nobody may inherit from Alarm, and a function marked final can't be
// replaced any further.
//
// YOUR TASK: the pricing of this shop ignores most of the special rules.
//   1. Write `override` after every function in Student, Sale and Member that is
//      meant to replace one of Pricing. Let the compiler show you which don't
//      match, and correct them. The class Pricing is right.
//   2. Sale is final. In Member, `label` is final: a member card always says
//      "member", also in classes derived from it.
//
// Check it:  ./cppling check override_final
// Stuck?     ./cppling hint override_final

#pragma once

#include <string>

class Pricing {
public:
    virtual ~Pricing() = default;

    // All prices are in cents.
    virtual long price(long base, int count) const { return base * count; }
    virtual long shipping(long total) const { return total >= 5000 ? 0 : 490; }
    virtual std::string label() const { return "normal"; }
};

// Students pay 20 % less.
class Student : public Pricing {
public:
    long price(long base, int count) { return base * count * 80 / 100; }
    std::string label() const { return "student"; }
};

// Buy three, pay two. Shipping is always free.
class Sale : public Pricing {
public:
    long price(long base, long count) const { return base * (count - count / 3); }
    long shiping(long) const { return 0; }
    std::string label() const { return "sale"; }
};

// Members get free shipping from 2000 cents.
class Member : public Pricing {
public:
    long shipping(int total) const { return total >= 2000 ? 0 : 490; }
    std::string label() { return "member"; }
};

// What the shop does with a price rule.
inline long checkout(const Pricing& rule, long base, int count) {
    const long total = rule.price(base, count);
    return total + rule.shipping(total);
}
