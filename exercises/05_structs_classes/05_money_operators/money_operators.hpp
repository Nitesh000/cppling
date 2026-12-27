// money_operators: Teaching + new tricks
//
// `a + b` works for numbers and strings. You can make it work for your own types
// as well: an operator is a function with a special name.
//
//     struct Point { int x = 0; int y = 0; };
//
//     Point operator+(const Point& a, const Point& b) {
//         return {a.x + b.x, a.y + b.y};
//     }
//
// Operators that change the left side, like `+=`, are usually methods. They
// return `*this`, the object itself, so that `a += b += c` works:
//
//     Point& operator+=(const Point& other) { x += other.x; ...; return *this; }
//
// Printing is an operator too. It gets the stream, writes to it and returns it:
//
//     std::ostream& operator<<(std::ostream& out, const Point& p) {
//         return out << p.x << '/' << p.y;
//     }
//
// Inside a class, write `friend` in front of an operator with two parameters: it
// is then an ordinary function that may use the private members.
//
// YOUR TASK: complete the operators of Money. Printing shows the amount with
// exactly two digits after the point: 12.05, 0.50, and -3.20 for a debt.
//
// Check it:  ./cppling check money_operators
// Stuck?     ./cppling hint money_operators

#pragma once

#include <ostream>

class Money {
public:
    Money() = default;  // zero
    explicit Money(int cents) : cents_(cents) {}

    int cents() const { return cents_; }

    // `= default` lets the compiler write it: equal when all members are equal.
    // It gives you != for free.
    friend bool operator==(const Money& a, const Money& b) = default;

    Money& operator+=(const Money& other) {
        // TODO
        cents_ = other.cents_;
        return *this;
    }

    friend Money operator+(const Money& a, const Money& b) {
        // TODO
        return a == b ? a : b;
    }

    friend Money operator-(const Money& a, const Money& b) {
        // TODO
        return a == b ? a : b;
    }

    // Three teas: price * 3
    friend Money operator*(const Money& price, int count) {
        // TODO
        return count == 0 ? price : Money{count};
    }

    friend std::ostream& operator<<(std::ostream& out, const Money& money) {
        // TODO
        return out << money.cents_;
    }

private:
    int cents_ = 0;
};
