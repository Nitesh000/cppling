// override_final: solution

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

// price lacked `const`, so it was a different function.
class Student : public Pricing {
public:
    long price(long base, int count) const override { return base * count * 80 / 100; }
    std::string label() const override { return "student"; }
};

// `long count` instead of `int count`, and a typo in shipping. Such things
// also happen when somebody changes the base class years later. With override
// everywhere, that change stops the build in every place that needs attention.
class Sale final : public Pricing {
public:
    long price(long base, int count) const override { return base * (count - count / 3); }
    long shipping(long) const override { return 0; }
    std::string label() const override { return "sale"; }
};

class Member : public Pricing {
public:
    long shipping(long total) const override { return total >= 2000 ? 0 : 490; }
    // `final` implies override. Writing just one of the words is common style.
    std::string label() const final override { return "member"; }
};

inline long checkout(const Pricing& rule, long base, int count) {
    const long total = rule.price(base, count);
    return total + rule.shipping(total);
}

// Use final for a reason, not by habit. It protects a rule that must hold, and
// it lets the compiler call the function directly. But it also annoys people
// who want to extend your class or replace it in a test.
// Useful warnings: -Wsuggest-override and -Woverloaded-virtual.
