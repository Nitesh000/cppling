#include "sqlite_repository.hpp"

#include <doctest/doctest.h>

#include <map>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

namespace {
// No database: a map is enough to test the rules.
struct FakeLoans : LoanRepository {
    std::map<std::string, Loan> all;
    std::optional<Loan> find(const std::string& book) override {
        auto it = all.find(book);
        return it == all.end() ? std::nullopt : std::optional(it->second);
    }
    std::vector<Loan> of_person(const std::string& person) override {
        std::vector<Loan> v;
        for (auto& [book, loan] : all)
            if (loan.person == person) v.push_back(loan);
        return v;
    }
    void save(const Loan& loan) override { all[loan.book] = loan; }
    void remove(const std::string& book) override { all.erase(book); }
};
template <class L>
constexpr bool takes_repository = std::is_constructible_v<L, LoanRepository&>;

template <class F>
std::string message(F f) {
    try {
        f();
    } catch (const std::exception& e) {
        return e.what();
    }
    return "(no exception)";
}
// A template, so this file also compiles while Lending still wants a Database.
template <class L>
void rules(LoanRepository& loans) {
    if constexpr (takes_repository<L>) {
        L lending(loans);
        CHECK(lending.lend("Emma", "ada", 100) == 114);
        CHECK((loans.find("Emma") == Loan{"Emma", "ada", 114}));
        CHECK(message([&] { lending.lend("Emma", "bob", 100); }) == "the book is not here");
        lending.lend("Alice", "ada", 101);
        lending.lend("Walden", "ada", 102);
        CHECK(message([&] { lending.lend("Ulysses", "ada", 102); }) == "3 books are enough");
        CHECK(message([&] { lending.lend("Ulysses", "ada", 114); }) == "3 books are enough");
        CHECK_MESSAGE(message([&] { lending.lend("Ulysses", "ada", 115); }) == "bring back the late books first", "this rule comes before the one with 3 books");
        CHECK(message([&] { lending.lend("Emma", "ada", 115); }) == "the book is not here");
        CHECK(!loans.find("Ulysses"));
        CHECK(lending.give_back("Emma", 114) == 0);
        CHECK(lending.give_back("Alice", 117) == 10);
        CHECK(message([&] { lending.give_back("Emma", 114); }) == "this book was not lent");
        CHECK(lending.lend("Emma", "bob", 114) == 128);
        CHECK(loans.of_person("ada").size() == 1);
    } else {
        (void)loans;
        FAIL("Lending cannot be made from a LoanRepository& yet");
    }
}
}  // namespace

TEST_CASE("Lending depends on the interface only") {
    CHECK_MESSAGE(takes_repository<Lending>, "the constructor should take a LoanRepository&");
    CHECK_MESSAGE((!std::is_constructible_v<Lending, Database&>), "Lending should know nothing about databases");
}

TEST_CASE("the rules, without a database") {
    FakeLoans loans;
    rules<Lending>(loans);
}

TEST_CASE("the rules, with SQLite") {
    Database db(":memory:");
    SqliteLoans loans(db);
    rules<Lending>(loans);
}

TEST_CASE("SqliteLoans: save, find, remove") {
    Database db(":memory:");
    SqliteLoans loans(db);
    CHECK(loans.find("Emma") == std::nullopt);
    loans.save({"Emma", "ada", 5});
    CHECK((loans.find("Emma") == Loan{"Emma", "ada", 5}));
    loans.save({"Emma", "O'Neil", 9});
    CHECK_MESSAGE((loans.find("Emma") == Loan{"Emma", "O'Neil", 9}), "saving again replaces the loan");
    loans.remove("Emma");
    CHECK(loans.find("Emma") == std::nullopt);
    CHECK_NOTHROW(loans.remove("Emma"));
}

TEST_CASE("SqliteLoans: of_person is ordered by book") {
    Database db(":memory:");
    SqliteLoans loans(db);
    for (std::string book : {"C", "A", "B"}) loans.save({book, "ada", 1});
    loans.save({"D", "bob", 1});
    CHECK((loans.of_person("ada") == std::vector<Loan>{{"A", "ada", 1}, {"B", "ada", 1}, {"C", "ada", 1}}));
    CHECK(loans.of_person("eve").empty());
}

TEST_CASE("SqliteLoans: the data is in the database, not in the object") {
    Database db(":memory:");
    SqliteLoans(db).save({"Emma", "ada", 5});
    SqliteLoans again(db);
    CHECK_MESSAGE(again.find("Emma").has_value(), "a second object for the same database should find it");
}
