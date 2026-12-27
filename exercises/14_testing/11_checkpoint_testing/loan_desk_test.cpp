// checkpoint_testing: Checkpoint: The strict librarian
//
// Your library is getting new software. You are the last person who looks at it
// before it goes live, and twelve different mistakes are waiting for you. Nobody
// tells you where. loan_desk.hpp describes what every function promises.
//
// Everything from this chapter helps:
//
//     a fake calendar        the desk asks a function for today's date. A
//                            std::chrono::sys_days counts days: today += std::chrono::days(3)
//     a fake notifier        write a small class that remembers its messages in a vector
//     subcases or tables     a fresh desk for every situation, fees as a table
//     both sides of borders  day 14 and day 15, book 3 and book 4, day 25 and day 26 late
//     nothing changed        after "false" or an exception, the desk is as before
//
// YOUR TASK: write the tests in this file until all planted bugs are caught. Go
// through the comment in loan_desk.hpp sentence by sentence.
//
// Check it:  ./cppling check checkpoint_testing
// Stuck?     ./cppling hint checkpoint_testing

#include "loan_desk.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using std::chrono::days;

namespace {
class FakeNotifier : public Notifier {
public:
    // TODO: remember the messages
    void notify(const std::string&, const std::string&) override {}
};
}  // namespace

TEST_CASE("the desk of a library") {
    std::chrono::sys_days today = std::chrono::year{2030} / 1 / 1;
    FakeNotifier notifier;
    LoanDesk desk([&] { return today; }, notifier);

    SUBCASE("a book that comes back in time costs nothing") {
        desk.borrow("Ada", "Dune");
        today += days(3);
        CHECK(desk.give_back("Dune") == 0);
    }

    // TODO: everything else
}
