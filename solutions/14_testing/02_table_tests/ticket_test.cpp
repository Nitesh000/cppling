// table_tests: solution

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
    // The expected prices are written down as numbers. Don't calculate them in the
    // test: then the test would repeat the code, together with its mistakes.
    const Case cases[] = {
        // Every age group with its first and its last year.
        {"a baby", 0, Day::weekday, false, 0},
        {"the last free year", 5, Day::weekday, false, 0},
        {"the first year of the child price", 6, Day::weekday, false, 700},
        {"the last year of the child price", 17, Day::weekday, false, 700},
        {"the first year of the adult price", 18, Day::weekday, false, 1200},
        {"the last year of the adult price", 64, Day::weekday, false, 1200},
        {"the first year of the senior price", 65, Day::weekday, false, 900},

        {"the weekend costs more", 30, Day::weekend, false, 1400},
        {"free stays free at the weekend", 3, Day::weekend, false, 0},

        // Rules that meet each other. This is where real bugs hide.
        {"a member pays less", 30, Day::weekday, true, 900},
        {"a child member would pay 400, so the minimum counts", 10, Day::weekday, true, 500},
        {"at the weekend the child member is above the minimum", 10, Day::weekend, true, 600},
        {"the minimum isn't for free tickets", 3, Day::weekday, true, 0},
    };
    for (const auto& c : cases) {
        CAPTURE(c.what);
        // CHECK and not REQUIRE: we want to see all wrong rows, not only the first.
        CHECK(ticket_price(c.age, c.day, c.member) == c.want);
    }
}
