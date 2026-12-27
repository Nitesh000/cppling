// money_operators: solution

#pragma once

#include <cstdlib>
#include <ostream>

class Money {
public:
    Money() = default;
    // explicit, so that nobody adds a plain 5 and wonders whether it meant
    // 5 cents or 5 euros.
    explicit Money(int cents) : cents_(cents) {}

    int cents() const { return cents_; }

    friend bool operator==(const Money& a, const Money& b) = default;

    Money& operator+=(const Money& other) {
        cents_ += other.cents_;
        return *this;
    }

    // `a` comes by value: it is a copy that we may change and return. So + is
    // built from +=, and the two can never disagree.
    friend Money operator+(Money a, const Money& b) { return a += b; }

    friend Money operator-(const Money& a, const Money& b) { return Money{a.cents_ - b.cents_}; }

    // No Money * Money: square euros make no sense. Only write operators whose
    // meaning everybody guesses correctly.
    friend Money operator*(const Money& price, int count) { return Money{price.cents_ * count}; }

    friend std::ostream& operator<<(std::ostream& out, const Money& money) {
        // The sign needs its own step: -50 / 100 is 0, and 0 has no minus.
        if (money.cents_ < 0) out << '-';
        const int amount = std::abs(money.cents_);
        const int rest = amount % 100;
        out << amount / 100 << '.';
        if (rest < 10) out << '0';
        return out << rest;
        // std::format("{}.{:02}", amount / 100, amount % 100) is an alternative.
        // std::setw and std::setfill work too, but setfill stays switched on in
        // the caller's stream, which has surprised many people.
    }

private:
    int cents_ = 0;
};
