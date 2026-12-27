// sqlite_transactions: solution
#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include "db.hpp"

class Transaction {
public:
    explicit Transaction(Database& db) : db_(db) { db_.exec("BEGIN IMMEDIATE"); }
    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

    ~Transaction() {
        // sqlite3_exec instead of db_.exec: a destructor must not throw. If SQLite has already rolled
        // back by itself, this fails, and that is fine.
        if (!done_) sqlite3_exec(db_.get(), "ROLLBACK", nullptr, nullptr, nullptr);
    }

    void commit() {
        db_.exec("COMMIT");
        // Only *after* success. If COMMIT throws, the destructor still rolls back.
        done_ = true;
    }

private:
    Database& db_;
    bool done_ = false;
};

// The work without a transaction, so that both functions below can wrap their own around it.
inline void move_money(Database& db, const std::string& from, const std::string& to, long amount) {
    if (amount <= 0) throw std::invalid_argument("the amount must be positive");
    Statement add(db, "UPDATE accounts SET balance = balance + ? WHERE name = ?");
    // An UPDATE that finds no row is no error for the database, so we have to look.
    add.bind(static_cast<std::int64_t>(amount), to).run();
    if (db.changes() != 1) throw std::invalid_argument("no such account: " + to);
    add.bind(static_cast<std::int64_t>(-amount), from).run();
    if (db.changes() != 1) throw std::invalid_argument("no such account: " + from);
    // Is there enough money? The CHECK in the table decides. "First SELECT the balance, then
    // UPDATE" is a classic bug if another program can write in between.
}

inline void transfer(Database& db, const std::string& from, const std::string& to, long amount) {
    Transaction t(db);
    move_money(db, from, to, amount);
    t.commit();
}

struct Payment {
    std::string to;
    long amount = 0;
};

inline void pay_all(Database& db, const std::string& from, const std::vector<Payment>& payments) {
    Transaction t(db);
    for (const auto& p : payments) move_money(db, from, p.to, p.amount);
    t.commit();
}

// SAVEPOINT is SQL's way to nest transactions. The pattern above, inner functions without and outer ones
// with a transaction, needs it rarely.
