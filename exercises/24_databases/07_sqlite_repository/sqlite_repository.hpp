// sqlite_repository: SQL in its own room
//
// Below, the rules of a library ("at most 3 books per person") and SQL are mixed in every line. So you
// can't test a rule without a database, and a change to a table touches the whole program.
//
// The usual cure is a *repository*: an interface that speaks the language of the rules, with no word
// about SQL.
//
//     Lending  ---uses--->  LoanRepository  <---implements---  SqliteLoans     (the real one)
//     (rules)               (interface)     <---implements---  a fake in the tests, just a std::map
//
// YOUR TASK: refactor.
//
// * `LoanRepository` is given. Write `SqliteLoans`, the only class that knows SQL.
// * `Lending` gets a `LoanRepository&` in its constructor, instead of the Database. It keeps its rules,
//   the order in which they are checked, and its messages.
//
// Check it:  ./cppling check sqlite_repository
// Stuck?     ./cppling hint sqlite_repository
#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "db.hpp"

struct Loan {
    std::string book;
    std::string person;
    int due_day = 0;
    bool operator==(const Loan&) const = default;
};

class LoanRepository {
public:
    virtual ~LoanRepository() = default;
    virtual std::optional<Loan> find(const std::string& book) = 0;            // who has this book?
    virtual std::vector<Loan> of_person(const std::string& person) = 0;      // ordered by book
    virtual void save(const Loan& loan) = 0;                                  // new, or replaces the loan of this book
    virtual void remove(const std::string& book) = 0;                         // no such loan: does nothing
};

// Uses the table loans (book TEXT PRIMARY KEY, person TEXT NOT NULL, due_day INTEGER NOT NULL). The constructor
// creates it, if it doesn't exist.
class SqliteLoans : public LoanRepository {
public:
    explicit SqliteLoans(Database& db) : db_(db) {
        // TODO
    }
    std::optional<Loan> find(const std::string&) override { return std::nullopt; }  // TODO
    std::vector<Loan> of_person(const std::string&) override { return {}; }         // TODO
    void save(const Loan&) override {}                                              // TODO
    void remove(const std::string&) override {}                                     // TODO

private:
    Database& db_;
};

class Lending {
public:
    explicit Lending(Database& db) : db_(db) {
        db_.exec("CREATE TABLE IF NOT EXISTS loans (book TEXT PRIMARY KEY, person TEXT NOT NULL, due_day INTEGER NOT NULL)");
    }

    // Lends a book for 14 days and returns the day when it has to be back.
    int lend(const std::string& book, const std::string& person, int today) {
        Statement taken(db_, "SELECT count(*) FROM loans WHERE book = ?");
        taken.bind(book).step();
        if (taken.integer(0) > 0) throw std::runtime_error("the book is not here");
        Statement late(db_, "SELECT count(*) FROM loans WHERE person = ? AND due_day < ?");
        late.bind(person, today).step();
        if (late.integer(0) > 0) throw std::runtime_error("bring back the late books first");
        Statement count(db_, "SELECT count(*) FROM loans WHERE person = ?");
        count.bind(person).step();
        if (count.integer(0) >= 3) throw std::runtime_error("3 books are enough");
        Statement(db_, "INSERT INTO loans VALUES (?, ?, ?)").bind(book, person, today + 14).run();
        return today + 14;
    }

    // Returns the fine: 5 cents for each day too late.
    int give_back(const std::string& book, int today) {
        Statement s(db_, "SELECT due_day FROM loans WHERE book = ?");
        if (!s.bind(book).step()) throw std::runtime_error("this book was not lent");
        int days = today - static_cast<int>(s.integer(0));
        Statement(db_, "DELETE FROM loans WHERE book = ?").bind(book).run();
        return days > 0 ? days * 5 : 0;
    }

private:
    Database& db_;
};
