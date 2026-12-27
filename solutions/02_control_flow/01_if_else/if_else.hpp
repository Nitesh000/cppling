// if_else: solution

#pragma once

inline int ticket_price(int age, bool is_student) {
    // Because `return` leaves the function, no `else` is needed: whoever gets to
    // the next line didn't match the lines before. Many professionals like this
    // style ("early return"), because the code doesn't wander to the right.
    if (age < 0) {
        return -1;
    }
    if (age < 6) {
        return 0;
    }
    // Before the rule for 65 and older, because the first rule that fits counts.
    // No need to repeat `age >= 6` here, we know it already.
    if (age < 18 || is_student) {
        return 8;
    }
    if (age >= 65) {
        return 9;
    }
    return 12;
}

inline bool is_cheap(int day, int hour) {
    // A comparison is already true or false, so it can be returned directly.
    // `if (...) { return true; } else { return false; }` is the long way round.
    // Without the parentheses, && would go first: "day 6, or day 7 in the
    // morning", and Saturday evening would be cheap.
    return (day == 6 || day == 7) && hour < 12;
}
