// calendar: solution

#pragma once

#include <chrono>
#include <optional>
#include <string>

using Date = std::chrono::year_month_day;

namespace detail {
inline bool is_weekend(std::chrono::sys_days day) {
    const std::chrono::weekday w{day};
    return w == std::chrono::Saturday || w == std::chrono::Sunday;
}
}  // namespace detail

inline std::optional<Date> make_date(int year, unsigned month, unsigned day) {
    // The explicit types prevent mixing up day and month. ok() knows leap years.
    const Date date{std::chrono::year{year}, std::chrono::month{month}, std::chrono::day{day}};
    if (!date.ok()) return std::nullopt;
    return date;
}

inline int days_between(Date from, Date to) {
    // As numbers, a difference is a simple minus. (Never divide a difference of
    // *local* times by 24 hours: with summer time some days have 23 or 25.)
    return static_cast<int>((std::chrono::sys_days{to} - std::chrono::sys_days{from}).count());
}

inline Date add_months(Date date, int count) {
    // Whether "one month after 31 January" is 28 February or 3 March is a decision
    // of the business. <chrono> doesn't guess, it gives you a date that isn't ok().
    const Date moved = date + std::chrono::months(count);
    if (moved.ok()) return moved;
    return moved.year() / moved.month() / std::chrono::last;
}

inline Date next_working_day(Date date) {
    // At most three rounds, and nobody has to think about remainders of 7. Real
    // programs also need a list of public holidays here.
    auto day = std::chrono::sys_days{date} + std::chrono::days(1);
    while (detail::is_weekend(day)) day += std::chrono::days(1);
    return day;
}

inline Date payday(std::chrono::year_month month) {
    std::chrono::sys_days day{month / std::chrono::last};
    while (detail::is_weekend(day)) day -= std::chrono::days(1);
    return day;
}
