#include "sqlite_transactions.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <type_traits>

namespace {
struct Bank {
    Database db{":memory:"};
    Bank() {
        db.exec(R"(CREATE TABLE accounts (name TEXT PRIMARY KEY, balance INTEGER NOT NULL CHECK (balance >= 0));
                   INSERT INTO accounts VALUES ('ada', 100), ('bob', 50), ('cleo', 0))");
    }
    std::string all() {
        Statement s(db, "SELECT group_concat(name || ' ' || balance, ', ') FROM (SELECT * FROM accounts ORDER BY name)");
        s.step();
        return s.text(0);
    }
    bool open_transaction() { return sqlite3_get_autocommit(db.get()) == 0; }
};
const std::string before = "ada 100, bob 50, cleo 0";
}  // namespace

TEST_CASE_FIXTURE(Bank, "a committed transaction stays") {
    {
        Transaction t(db);
        db.exec("UPDATE accounts SET balance = 1 WHERE name = 'ada'");
        t.commit();
        CHECK(!open_transaction());
    }
    CHECK(all() == "ada 1, bob 50, cleo 0");
    CHECK(!open_transaction());
}

TEST_CASE_FIXTURE(Bank, "without commit, everything is forgotten") {
    {
        Transaction t(db);
        db.exec("UPDATE accounts SET balance = 1 WHERE name = 'ada'");
    }
    CHECK_MESSAGE(!open_transaction(), "the transaction is still open");
    CHECK(all() == before);
    CHECK_THROWS_AS(([&] {
                        Transaction t(db);
                        db.exec("DELETE FROM accounts");
                        throw std::runtime_error("power cut");
                    }()),
                    std::runtime_error);
    CHECK(all() == before);
}

TEST_CASE_FIXTURE(Bank, "a commit that fails") {
    db.exec(R"(PRAGMA foreign_keys = ON;
               CREATE TABLE cards (owner TEXT REFERENCES accounts(name) DEFERRABLE INITIALLY DEFERRED))");
    {
        Transaction t(db);
        db.exec("INSERT INTO cards VALUES ('nobody')");  // checked only at the commit
        CHECK_THROWS_AS(t.commit(), SqlError);
    }
    CHECK_MESSAGE(!open_transaction(), "after a failed commit the transaction is still open: somebody has to roll it back");
    Statement s(db, "SELECT count(*) FROM cards");
    s.step();
    CHECK(s.integer(0) == 0);
}

TEST_CASE_FIXTURE(Bank, "the database may have rolled back by itself") {
    // After some errors SQLite does that. The destructor must live with it: an exception out of a
    // destructor would end the program.
    {
        Transaction t(db);
        db.exec("ROLLBACK");
    }
    CHECK(all() == before);
}

TEST_CASE("a transaction cannot be copied") {
    CHECK(!std::is_copy_constructible_v<Transaction>);
}

TEST_CASE_FIXTURE(Bank, "transfer") {
    transfer(db, "ada", "bob", 30);
    CHECK(all() == "ada 70, bob 80, cleo 0");
    transfer(db, "ada", "cleo", 70);
    CHECK(all() == "ada 0, bob 80, cleo 70");
}

TEST_CASE_FIXTURE(Bank, "a transfer that is impossible changes nothing") {
    CHECK_THROWS_AS(transfer(db, "ada", "bob", 101), SqlError);
    CHECK_MESSAGE(all() == before, "money was made out of nothing");
    CHECK_THROWS_AS(transfer(db, "ada", "nobody", 10), std::invalid_argument);
    CHECK_MESSAGE(all() == before, "money went to an account that doesn't exist");
    CHECK_THROWS_AS(transfer(db, "nobody", "ada", 10), std::invalid_argument);
    CHECK_THROWS_AS(transfer(db, "ada", "bob", 0), std::invalid_argument);
    CHECK_THROWS_AS(transfer(db, "ada", "bob", -5), std::invalid_argument);
    CHECK(all() == before);
    CHECK(!open_transaction());
    transfer(db, "ada", "bob", 1);
    CHECK(all() == "ada 99, bob 51, cleo 0");
}

TEST_CASE_FIXTURE(Bank, "pay_all pays all or nobody") {
    CHECK_NOTHROW(pay_all(db, "ada", {{"bob", 10}, {"cleo", 20}}));
    CHECK(all() == "ada 70, bob 60, cleo 20");
    CHECK_THROWS_AS(pay_all(db, "ada", {{"bob", 10}, {"cleo", 61}}), SqlError);
    CHECK_MESSAGE(all() == "ada 70, bob 60, cleo 20", "bob was paid, cleo wasn't");
    CHECK_THROWS_AS(pay_all(db, "ada", {{"bob", 10}, {"nobody", 1}}), std::invalid_argument);
    CHECK(all() == "ada 70, bob 60, cleo 20");
    CHECK(!open_transaction());
}
