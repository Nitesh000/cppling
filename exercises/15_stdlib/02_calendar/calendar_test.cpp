#include "calendar.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <optional>
#include <string>

using namespace std::chrono;

namespace {
std::string text(Date d) {
    return std::to_string(static_cast<int>(d.year())) + "-" + std::to_string(static_cast<unsigned>(d.month())) + "-" +
           std::to_string(static_cast<unsigned>(d.day()));
}
std::string text(const std::optional<Date>& d) { return d ? text(*d) : "nothing"; }
Date date(int y, unsigned m, unsigned d) { return year{y} / month{m} / day{d}; }
}  // namespace

TEST_CASE("only days that exist become a date") {
    CHECK(text(make_date(2030, 12, 31)) == "2030-12-31");
    CHECK(text(make_date(2028, 2, 29)) == "2028-2-29");
    CHECK(text(make_date(2030, 2, 29)) == "nothing");
    CHECK_MESSAGE(text(make_date(2100, 2, 29)) == "nothing", "2100 isn't a leap year");
    CHECK(text(make_date(2030, 4, 31)) == "nothing");
    CHECK(text(make_date(2030, 0, 1)) == "nothing");
    CHECK(text(make_date(2030, 13, 1)) == "nothing");
    CHECK(text(make_date(2030, 1, 0)) == "nothing");
}

TEST_CASE("days between two dates") {
    CHECK(days_between(date(2030, 1, 1), date(2030, 1, 1)) == 0);
    CHECK(days_between(date(2030, 1, 31), date(2030, 2, 1)) == 1);
    CHECK(days_between(date(2028, 1, 1), date(2029, 1, 1)) == 366);
    CHECK(days_between(date(2030, 1, 1), date(2031, 1, 1)) == 365);
    CHECK(days_between(date(2030, 3, 1), date(2030, 2, 1)) == -28);
    CHECK(days_between(date(1969, 12, 31), date(1970, 1, 2)) == 2);
}

TEST_CASE("adding months") {
    CHECK(text(add_months(date(2030, 5, 15), 1)) == "2030-6-15");
    CHECK(text(add_months(date(2030, 11, 5), 3)) == "2031-2-5");
    CHECK(text(add_months(date(2030, 1, 5), -1)) == "2029-12-5");
    CHECK(text(add_months(date(2030, 5, 15), 0)) == "2030-5-15");
}

TEST_CASE("a month that is too short gives its last day") {
    CHECK(text(add_months(date(2030, 1, 31), 1)) == "2030-2-28");
    CHECK(text(add_months(date(2028, 1, 31), 1)) == "2028-2-29");
    CHECK(text(add_months(date(2030, 3, 31), 1)) == "2030-4-30");
    CHECK(text(add_months(date(2028, 2, 29), 12)) == "2029-2-28");
    CHECK_MESSAGE(text(add_months(date(2030, 2, 28), 1)) == "2030-3-28", "the same day, not the last day");
}

TEST_CASE("the next working day") {
    // 4 January 2030 is a Friday.
    CHECK(text(next_working_day(date(2030, 1, 3))) == "2030-1-4");
    CHECK(text(next_working_day(date(2030, 1, 4))) == "2030-1-7");
    CHECK(text(next_working_day(date(2030, 1, 5))) == "2030-1-7");
    CHECK(text(next_working_day(date(2030, 1, 6))) == "2030-1-7");
    CHECK(text(next_working_day(date(2027, 12, 31))) == "2028-1-3");
}

TEST_CASE("payday is the last working day of the month") {
    CHECK_MESSAGE(text(payday(year{2030} / January)) == "2030-1-31", "a Thursday");
    CHECK_MESSAGE(text(payday(year{2030} / March)) == "2030-3-29", "31 March 2030 is a Sunday");
    CHECK_MESSAGE(text(payday(year{2030} / August)) == "2030-8-30", "31 August 2030 is a Saturday");
    CHECK(text(payday(year{2028} / February)) == "2028-2-29");
}
