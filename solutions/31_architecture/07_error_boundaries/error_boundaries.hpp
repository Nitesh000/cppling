// error_boundaries: solution

#pragma once

#include "storage.hpp"

#include <exception>
#include <expected>
#include <string>
#include <utility>
#include <vector>

enum class TransferError { InvalidAmount, UnknownAccount, NotEnoughMoney };

struct Response {
    int status = 0;
    std::string body;
};

// No try/catch at all: this function can't repair a database, so it doesn't
// pretend to. All checks come before the first change.
inline std::expected<long, TransferError> withdraw(Accounts& accounts, const std::string& id, long amount) {
    if (amount <= 0) return std::unexpected(TransferError::InvalidAmount);
    const auto balance = accounts.load(id);
    if (!balance) return std::unexpected(TransferError::UnknownAccount);
    if (*balance < amount) return std::unexpected(TransferError::NotEnoughMoney);
    accounts.store(id, *balance - amount);
    return *balance - amount;
}

inline Response to_response(TransferError e) {
    // No default: with a new enumerator the compiler warns about this switch.
    switch (e) {
        case TransferError::InvalidAmount: return {400, "the amount must be positive"};
        case TransferError::UnknownAccount: return {404, "unknown account"};
        case TransferError::NotEnoughMoney: return {409, "not enough money"};
    }
    std::unreachable();
}

template <class Storage>
Response handle_withdraw(Storage& accounts, const std::string& id, long amount, std::vector<std::string>& log) {
    // The one place with catch (...). In a web server this is a middleware around
    // all handlers, so that nobody has to write it again.
    try {
        auto result = withdraw(accounts, id, amount);
        if (!result) return to_response(result.error());
        return {200, "balance: " + std::to_string(*result)};
    } catch (const DatabaseError& e) {
        // Always catch by const reference. `catch (std::exception e)` copies only
        // the base class, and what() of the copy has lost the text.
        log.push_back(std::string("database: ") + e.what());
        if (e.temporary) return {503, "please try again later"};
        return {500, "internal error"};
    } catch (const std::exception& e) {
        log.push_back(std::string("unexpected: ") + e.what());
        return {500, "internal error"};
    } catch (...) {
        log.push_back("unknown exception");
        return {500, "internal error"};
    }
}
