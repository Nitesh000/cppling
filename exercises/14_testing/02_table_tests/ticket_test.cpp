// table_tests: Tables full of cases
//
// Ten test cases that differ only in their numbers are tiring to read. Put the
// numbers into a table and loop over it:
//
//     struct Case { std::string what; int input; int want; };
//     const Case cases[] = {
//         {"a leap year", 2024, 366},
//         {"a normal year", 2025, 365},
//     };
//     for (const auto& c : cases) {
//         CAPTURE(c.what);              // shown when a CHECK in this block fails
//         CHECK(days_in(c.input) == c.want);
//     }
//
// Without CAPTURE a failure would say "366 == 365", and you would have to guess
// which row it was. A new case is now one line, so people really add them.
//
// YOUR TASK: ticket.hpp has rules that work together: age, day and membership.
// Fill the table until every planted bug is caught. Think about both sides of each
// border, and about combinations. Don't change ticket.hpp.
//
// Check it:  ./cppling check table_tests
// Stuck?     ./cppling hint table_tests

#include "ticket.hpp"

#include <doctest/doctest.h>

#include <string>

TEST_CASE("ticket prices") {
    struct Case {
        std::string what;
        int age;
        Day day;
        bool member;
        int want;
    };
    const Case cases[] = {
        {"an adult on a weekday", 30, Day::weekday, false, 1200},
        // TODO: more rows
    };
    for (const auto& c : cases) {
        CAPTURE(c.what);
        CHECK(ticket_price(c.age, c.day, c.member) == c.want);
    }
}
