// sqlite_repository: solution
#pragma once

#include <algorithm>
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

class SqliteLoans : public LoanRepository {
public:
    // In a real program, a migration creates the table.
    explicit SqliteLoans(Database& db) : db_(db) {
        db_.exec("CREATE TABLE IF NOT EXISTS loans (book TEXT PRIMARY KEY, person TEXT NOT NULL, due_day INTEGER NOT NULL)");
    }

    std::optional<Loan> find(const std::string& book) override {
        Statement s(db_, "SELECT book, person, due_day FROM loans WHERE book = ?");
        if (!s.bind(book).step()) return std::nullopt;
        return read(s);
    }

    std::vector<Loan> of_person(const std::string& person) override {
        Statement s(db_, "SELECT book, person, due_day FROM loans WHERE person = ? ORDER BY book");
        s.bind(person);
        std::vector<Loan> loans;
        while (s.step()) loans.push_back(read(s));
        return loans;
    }

    // "Upsert": insert, or update if the key exists. In one statement, so nobody gets in between.
    void save(const Loan& loan) override {
        Statement s(db_, R"(INSERT INTO loans (book, person, due_day) VALUES (?, ?, ?)
                            ON CONFLICT (book) DO UPDATE SET person = excluded.person, due_day = excluded.due_day)");
        s.bind(loan.book, loan.person, loan.due_day).run();
    }

    void remove(const std::string& book) override { Statement(db_, "DELETE FROM loans WHERE book = ?").bind(book).run(); }

private:
    // From a row to an object, in one place for all queries.
    static Loan read(const Statement& s) { return {s.text(0), s.text(1), static_cast<int>(s.integer(2))}; }

    Database& db_;
};

// Now you can read the rules, and nothing but the rules.
class Lending {
public:
    explicit Lending(LoanRepository& loans) : loans_(loans) {}

    int lend(const std::string& book, const std::string& person, int today) {
        if (loans_.find(book)) throw std::runtime_error("the book is not here");
        auto theirs = loans_.of_person(person);
        if (std::ranges::any_of(theirs, [&](const Loan& l) { return l.due_day < today; }))
            throw std::runtime_error("bring back the late books first");
        if (theirs.size() >= 3) throw std::runtime_error("3 books are enough");
        Loan loan{book, person, today + 14};
        loans_.save(loan);
        return loan.due_day;
    }

    int give_back(const std::string& book, int today) {
        auto loan = loans_.find(book);
        if (!loan) throw std::runtime_error("this book was not lent");
        loans_.remove(book);
        return std::max(0, today - loan->due_day) * 5;
    }

private:
    LoanRepository& loans_;
};

// Not every program needs this. For a small tool with ten queries, plain SQL is easier to read. It pays
// when there are real rules, many tests, or a second way of storing. Keep the interface small and in
// the language of the rules: a method query(sql) in it would give the game away.
