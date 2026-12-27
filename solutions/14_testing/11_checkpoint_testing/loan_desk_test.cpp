// checkpoint_testing: solution

#include "loan_desk.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using std::chrono::days;

namespace {
// A handwritten fake is often simpler than a mocking library. It only records. The
// tests decide afterwards what they want to know.
class FakeNotifier : public Notifier {
public:
    std::vector<std::string> messages;
    void notify(const std::string& member, const std::string& text) override { messages.push_back(member + ": " + text); }
};

// Everything the tests share. Each test case and subcase gets its own.
struct Library {
    std::chrono::sys_days today = std::chrono::year{2030} / 1 / 1;
    FakeNotifier notifier;
    LoanDesk desk{[this] { return today; }, notifier};
};
}  // namespace

// TEST_CASE_FIXTURE is doctest's version of TEST_F.
TEST_CASE_FIXTURE(Library, "borrowing") {
    desk.borrow("Ada", "Dune");
    CHECK(desk.books_of("Ada") == 1);

    SUBCASE("a book can't be lent twice, not even to the same member") {
        CHECK_THROWS_AS(desk.borrow("Ben", "Dune"), std::invalid_argument);
        CHECK_THROWS_AS(desk.borrow("Ada", "Dune"), std::invalid_argument);
        CHECK(desk.books_of("Ben") == 0);
        CHECK(desk.books_of("Ada") == 1);
    }

    SUBCASE("three books are allowed, four are not") {
        desk.borrow("Ada", "Emma");
        desk.borrow("Ada", "Momo");
        CHECK(desk.books_of("Ada") == 3);
        CHECK_THROWS_AS(desk.borrow("Ada", "Ulysses"), std::invalid_argument);
        CHECK(desk.books_of("Ada") == 3);
        // The limit is per member, not for the whole library.
        CHECK_NOTHROW(desk.borrow("Ben", "Ulysses"));
        // And there is room again after returning one.
        desk.give_back("Emma");
        CHECK_NOTHROW(desk.borrow("Ada", "Emma"));
    }
}

TEST_CASE("the fee for a late book") {
    struct Case {
        int after_days;
        int fee;
    };
    for (const auto [after_days, fee] : {Case{0, 0}, {14, 0}, {15, 20}, {16, 40}, {39, 500}, {40, 500}, {400, 500}}) {
        Library library;
        library.desk.borrow("Ada", "Dune");
        library.today += days(after_days);
        CAPTURE(after_days);
        CHECK(library.desk.give_back("Dune") == fee);
    }
}

TEST_CASE_FIXTURE(Library, "a book that isn't lent") {
    CHECK_THROWS_AS(desk.give_back("Dune"), std::out_of_range);
    CHECK_THROWS_AS(desk.extend("Dune"), std::out_of_range);
    desk.borrow("Ada", "Dune");
    desk.give_back("Dune");
    CHECK_THROWS_AS(desk.give_back("Dune"), std::out_of_range);
    CHECK(desk.books_of("Ada") == 0);
}

TEST_CASE_FIXTURE(Library, "extending a loan") {
    desk.borrow("Ada", "Dune");

    SUBCASE("adds 7 days to the due date, not to today") {
        today += days(4);
        CHECK(desk.extend("Dune"));
        // Due on day 21 now. The fee tells us the due date, which we can't see.
        today += days(18);
        CHECK(desk.give_back("Dune") == 20);
    }

    SUBCASE("works on the due date itself") {
        today += days(14);
        CHECK(desk.extend("Dune"));
        today += days(7);
        CHECK(desk.give_back("Dune") == 0);
    }

    SUBCASE("doesn't work once the loan is overdue, and changes nothing") {
        today += days(15);
        CHECK_FALSE(desk.extend("Dune"));
        CHECK(desk.give_back("Dune") == 20);
    }

    SUBCASE("works only once") {
        CHECK(desk.extend("Dune"));
        CHECK_FALSE(desk.extend("Dune"));
        today += days(22);
        CHECK(desk.give_back("Dune") == 20);
    }

    SUBCASE("is possible again after the book was lent anew") {
        CHECK(desk.extend("Dune"));
        desk.give_back("Dune");
        desk.borrow("Ben", "Dune");
        CHECK(desk.extend("Dune"));
    }
}

TEST_CASE_FIXTURE(Library, "reminders") {
    desk.borrow("Ada", "Dune");
    today += days(2);
    desk.borrow("Ben", "Emma");

    SUBCASE("nobody is bothered early") {
        today += days(10);  // Dune is due in 2 days
        CHECK(desk.remind() == 0);
        CHECK(notifier.messages.empty());
    }

    SUBCASE("one day before the due date") {
        today += days(11);
        CHECK(desk.remind() == 1);
        CHECK(notifier.messages == std::vector<std::string>{"Ada: Dune is due tomorrow"});
    }

    SUBCASE("on the due date itself there is no message") {
        today += days(12);
        CHECK(desk.remind() == 0);
    }

    SUBCASE("overdue and due tomorrow at the same time") {
        // One situation with both kinds shows that they aren't mixed up, and that
        // each message goes to the right member.
        today += days(13);
        CHECK(desk.remind() == 2);
        CHECK(notifier.messages == std::vector<std::string>{"Ada: Dune is overdue", "Ben: Emma is due tomorrow"});
    }
}
