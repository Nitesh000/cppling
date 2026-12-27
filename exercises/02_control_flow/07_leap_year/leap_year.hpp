#pragma once

// A year has 366 days if it can be divided by 4. Years that end in 00 are the
// exception: they must be divisible by 400 as well.
inline bool is_leap_year(int year) {
    if (year % 400 == 0) {
        return true;
    }
    if (year % 100 == 0) {
        return false;
    }
    return year % 4 == 0;
}

// The number of days in a month, from 1 (January) to 12 (December).
// There is no month 0 or 13: those have 0 days.
inline int days_in_month(int month, int year) {
    switch (month) {
        case 2: return is_leap_year(year) ? 29 : 28;  // condition ? if_true : if_false
        case 4: case 6: case 9: case 11: return 30;
        case 1: case 3: case 5: case 7: case 8: case 10: case 12: return 31;
        default: return 0;
    }
}
