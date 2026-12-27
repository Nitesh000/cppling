// error_boundaries: Three kinds of "it didn't work"
//
// Good programs have a plan for errors, not a try/catch wherever it hurt last
// time. A plan that works well asks: WHO can do something about it?
//
//   1. expected     "not enough money". Part of the job. The caller decides, so
//                   it's in the return type:  std::expected<T, Error>
//   2. environment  "the database is gone". Nobody nearby can help. An exception
//                   flies to the border, where one place handles it
//   3. a bug        "index out of range". The code is wrong. Log all details, say
//                   sorry, and never go on as if nothing had happened
//
// At the border to the outside every error is translated ONCE: details go to the
// log, a clear and harmless message goes to the user. Details in the answer help
// attackers, and no user can do anything with "syntax error near SELECT".
//
//     std::expected<int, Error> r = std::unexpected(Error::TooOld);
//     if (!r) handle(r.error());  else use(*r);
//
// YOUR TASK: the code below swallows errors, shows secrets, and mixes everything.
// Repair both functions.
//   withdraw: returns the new balance or a TransferError. Exceptions from the
//     storage are not its business: they fly through. If anything fails, nothing
//     is stored. An amount of 0 or less is InvalidAmount
//   handle_withdraw: the border. It never throws.
//     success                      200  "balance: 70"
//     InvalidAmount                400  "the amount must be positive"
//     UnknownAccount               404  "unknown account"
//     NotEnoughMoney               409  "not enough money"
//     DatabaseError, temporary     503  "please try again later"
//     every other exception        500  "internal error"
//     Only for the last two: add one line to the log with what() in it. For
//     something that isn't a std::exception, the log says "unknown exception"
//
// Check it:  ./cppling check error_boundaries
// Stuck?     ./cppling hint error_boundaries

#pragma once

#include "storage.hpp"

#include <exception>
#include <expected>
#include <string>
#include <vector>

enum class TransferError { InvalidAmount, UnknownAccount, NotEnoughMoney };

struct Response {
    int status = 0;
    std::string body;
};

inline std::expected<long, TransferError> withdraw(Accounts& accounts, const std::string& id, long amount) {
    try {
        const long balance = accounts.load(id).value_or(0);
        accounts.store(id, balance - amount);
        if (balance < amount) return std::unexpected(TransferError::NotEnoughMoney);
        return balance - amount;
    } catch (...) {
        return 0;
    }
}

template <class Storage>
Response handle_withdraw(Storage& accounts, const std::string& id, long amount, std::vector<std::string>& log) {
    try {
        auto result = withdraw(accounts, id, amount);
        if (result) return {200, "balance: " + std::to_string(*result)};
        return {500, "error number " + std::to_string(static_cast<int>(result.error()))};
    } catch (std::exception e) {
        log.push_back(e.what());
        return {200, e.what()};
    }
}
