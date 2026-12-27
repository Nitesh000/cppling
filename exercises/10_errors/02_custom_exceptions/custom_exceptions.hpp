// custom_exceptions: Errors that carry facts
//
// A message is made for people. A program that wants to react needs facts, so
// real projects define their own exception types. Derive from
// `std::runtime_error`, hand it the message, and add members:
//
//     class FileMissing : public std::runtime_error {
//     public:
//         explicit FileMissing(std::string path)
//             : std::runtime_error("no such file: " + path), path_(std::move(path)) {}
//         const std::string& path() const { return path_; }
//     private:
//         std::string path_;
//     };
//
// Families of exceptions are useful: a handler for the base class catches all
// classes derived from it. Handlers are tried from top to bottom, and the first
// one that fits wins. In a handler, `throw;` passes the current exception on.
//
// YOUR TASK:
//   1. InsufficientFunds: the message is "missing 30 euros", missing() returns 30
//      (what was wanted minus the balance).
//   2. CardExpired: the message is "card expired in 2019", year() returns 2019.
//   3. Card::pay throws CardExpired when the card's last year is before the
//      current year, else InsufficientFunds when the balance is too small. A
//      payment that fails takes no money.
//   4. explain calls pay and returns "paid", "top up 30 euros", "order a new
//      card" or, for every other PaymentError, "payment failed: " + its message.
//   5. audited_pay writes the message to the log and passes the exception on.
//      Something gets lost on the way. Repair it.
//
// Check it:  ./cppling check custom_exceptions
// Stuck?     ./cppling hint custom_exceptions

#pragma once

#include <stdexcept>
#include <string>
#include <vector>

// The base class of the family.
class PaymentError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;  // take over its constructors
};

class InsufficientFunds : public PaymentError {
public:
    InsufficientFunds(int balance, int wanted) : PaymentError("TODO") {
        (void)balance, (void)wanted;  // TODO
    }
    int missing() const { return 0; }  // TODO
};

class CardExpired : public PaymentError {
public:
    explicit CardExpired(int year) : PaymentError("TODO") {
        (void)year;  // TODO
    }
    int year() const { return 0; }  // TODO
};

class Card {
public:
    Card(int balance, int last_year) : balance_(balance), last_year_(last_year) {}
    virtual ~Card() = default;

    virtual void pay(int euros, int current_year) {
        (void)current_year;  // TODO: throw when the payment is impossible.
        balance_ -= euros;
    }

    int balance() const { return balance_; }
    int last_year() const { return last_year_; }

private:
    int balance_;
    int last_year_;
};

inline std::string explain(Card& card, int euros, int current_year) {
    // TODO
    card.pay(euros, current_year);
    return "paid";
}

inline void audited_pay(Card& card, int euros, int current_year, std::vector<std::string>& log) {
    try {
        card.pay(euros, current_year);
    } catch (PaymentError e) {
        log.push_back(e.what());
        throw e;
    }
}
