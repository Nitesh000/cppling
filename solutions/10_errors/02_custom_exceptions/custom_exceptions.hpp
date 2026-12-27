// custom_exceptions: solution

#pragma once

#include <stdexcept>
#include <string>
#include <vector>

// Large libraries usually have one base class like this, so that users can
// catch everything the library throws with a single handler.
class PaymentError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class InsufficientFunds : public PaymentError {
public:
    // Store the fact and build the message from it. Nobody should have to
    // take a message apart to find the number.
    InsufficientFunds(int balance, int wanted)
        : PaymentError("missing " + std::to_string(wanted - balance) + " euros"), missing_(wanted - balance) {}
    int missing() const { return missing_; }

private:
    int missing_;
};

class CardExpired : public PaymentError {
public:
    explicit CardExpired(int year) : PaymentError("card expired in " + std::to_string(year)), year_(year) {}
    int year() const { return year_; }

private:
    int year_;
};

class Card {
public:
    Card(int balance, int last_year) : balance_(balance), last_year_(last_year) {}
    virtual ~Card() = default;

    virtual void pay(int euros, int current_year) {
        // All checks first, all changes afterwards: a failed payment then
        // cannot leave the card in a half-changed state.
        if (last_year_ < current_year) throw CardExpired(last_year_);
        if (balance_ < euros) throw InsufficientFunds(balance_, euros);
        balance_ -= euros;
    }

    int balance() const { return balance_; }
    int last_year() const { return last_year_; }

private:
    int balance_;
    int last_year_;
};

inline std::string explain(Card& card, int euros, int current_year) {
    try {
        card.pay(euros, current_year);
        return "paid";
    } catch (const InsufficientFunds& e) {
        // The special cases come first. With PaymentError at the top, the
        // others would never be reached (and the compiler warns about it).
        return "top up " + std::to_string(e.missing()) + " euros";
    } catch (const CardExpired&) {
        return "order a new card";
    } catch (const PaymentError& e) {
        return std::string("payment failed: ") + e.what();
    }
}

inline void audited_pay(Card& card, int euros, int current_year, std::vector<std::string>& log) {
    try {
        card.pay(euros, current_year);
    } catch (const PaymentError& e) {
        // Two mistakes were here. Catching by value copies only the
        // PaymentError part (slicing, as in the last chapter), and `throw e;`
        // throws a new exception of the type of `e`. A plain `throw;` passes
        // on the original object.
        log.push_back(e.what());
        throw;
    }
}
