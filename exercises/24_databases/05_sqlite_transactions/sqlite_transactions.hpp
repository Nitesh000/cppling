// sqlite_transactions: All or nothing
//
// Moving 50 from ada to bob takes two UPDATEs. If the program stops between them, 50 has vanished
// from the world. A *transaction* ties statements together: all of them happen, or none.
//
//     BEGIN IMMEDIATE        start (IMMEDIATE: and reserve the right to write now)
//       UPDATE ...
//       UPDATE ...
//     COMMIT                 now it is true, for everybody, also after a power cut
//     ROLLBACK               or: forget all of it
//
// In C++, exceptions can leave a function at nearly every line. So who calls ROLLBACK? A destructor,
// of course! The guard rolls back unless somebody has said commit():
//
//     Transaction t(db);
//     ... anything may throw here ...
//     t.commit();
//
// There is a trap: COMMIT itself can fail (another program is writing, or a rule is checked only at
// the end). Then the transaction is still open.
//
// YOUR TASK: `Transaction` compiles but is broken, and `transfer` and `pay_all` don't use it. Repair
// that. If anything goes wrong, an exception comes out, and the database is as before, with no open
// transaction. A Transaction can't be copied.
//
// Check it:  ./cppling check sqlite_transactions
// Stuck?     ./cppling hint sqlite_transactions
#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include "db.hpp"  // Database: exec, changes. Statement: bind, step, run

class Transaction {
public:
    explicit Transaction(Database& db) : db_(db) { db_.exec("BEGIN IMMEDIATE"); }
    ~Transaction() {}

    void commit() { db_.exec("COMMIT"); }

private:
    Database& db_;
};

// The table: accounts (name TEXT PRIMARY KEY, balance INTEGER NOT NULL CHECK (balance >= 0))

// Moves money. Throws std::invalid_argument if amount isn't positive or if one of the accounts doesn't
// exist, and an SqlError if there isn't enough money (the CHECK of the table sees to that).
inline void transfer(Database& db, const std::string& from, const std::string& to, long amount) {
    if (amount <= 0) throw std::invalid_argument("the amount must be positive");
    Statement add(db, "UPDATE accounts SET balance = balance + ? WHERE name = ?");
    add.bind(static_cast<std::int64_t>(amount), to).run();
    add.bind(static_cast<std::int64_t>(-amount), from).run();
}

struct Payment {
    std::string to;
    long amount = 0;
};

// Pays the wages. If one payment is impossible, nobody gets anything. (A transaction cannot be started
// inside of another one.)
inline void pay_all(Database& db, const std::string& from, const std::vector<Payment>& payments) {
    for (const auto& p : payments) transfer(db, from, p.to, p.amount);
}
