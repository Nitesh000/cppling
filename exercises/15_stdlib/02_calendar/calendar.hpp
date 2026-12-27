// calendar: Thirty days hath September
//
// Leap years, months of different lengths, weekdays: calendars are full of traps.
// <chrono> knows them all. There are two ways to look at a day:
//
//     year_month_day   three fields, as people write it. Can be nonsense: check .ok()
//     sys_days         days since 1 January 1970, one number. Good for calculating
//
//     using namespace std::chrono;
//     year_month_day birthday = year{2000} / 2 / 29;
//     sys_days day = birthday;                         // to a number ...
//     year_month_day party{day + days(100)};           // ... and back to fields
//     weekday{day} == Tuesday
//     (year{2030} / 2 / last).day()                    // the last day of February
//
// Adding *days* is done with sys_days. Adding *months* is done with the fields:
// `birthday + months(1)` changes only the month. So 31 January plus one month gives
// "31 February", which isn't ok(), and you have to decide what that should mean.
//
// YOUR TASK: write the five functions. All dates you get are ok().
//
// Check it:  ./cppling check calendar
// Stuck?     ./cppling hint calendar

#pragma once

#include <chrono>
#include <optional>
#include <string>

using Date = std::chrono::year_month_day;

// A date from three numbers, or nothing if there is no such day.
inline std::optional<Date> make_date(int year, unsigned month, unsigned day) {
    return std::nullopt;  // TODO
}

// How many days from `from` until `to`? Negative if `to` is earlier.
inline int days_between(Date from, Date to) {
    return -9999;  // TODO
}

// The same day `count` months later. If that month is too short: its last day.
inline Date add_months(Date date, int count) {
    return date;  // TODO
}

// The next day after `date` that isn't a Saturday or a Sunday.
inline Date next_working_day(Date date) {
    return date;  // TODO
}

// Salaries are paid on the last working day (Monday to Friday) of the month.
inline Date payday(std::chrono::year_month month) {
    return {};  // TODO
}
