// if_else: What does the ticket cost?
//
// `if` runs a block only when its condition is true. The first true condition
// wins, and the rest of the chain is skipped:
//
//     if (degrees < 0) {
//         std::cout << "ice";
//     } else if (degrees < 100) {
//         std::cout << "water";      // here we know: 0 or more, and less than 100
//     } else {
//         std::cout << "steam";
//     }
//
// Conditions compare with ==  !=  <  <=  >  >=  and are joined with && (and),
// || (or) and ! (not). Careful: == compares, a single = stores a value. And && is
// done before ||, just as * is done before +, so use parentheses when you mix them.
//
// The code sits in functions, which the tests call. `return value;` ends the
// function at once and hands back the value.
//
// YOUR TASK: write both functions, following the rules above each of them.
//
// Check it:  ./cppling check if_else
// Stuck?     ./cppling hint if_else

#pragma once

// The price of a cinema ticket in euros. The first rule that fits counts:
//   - an age below 0 is a typing mistake: return -1
//   - children under 6 get in free: 0
//   - everybody under 18, and every student of any age: 8
//   - from 65 years on: 9
//   - everybody else: 12
inline int ticket_price(int age, bool is_student) {
    // TODO
    return 12;
}

// The museum is cheap at the weekend before noon. Days go from 1 (Monday)
// to 7 (Sunday), hours from 0 to 23. True on days 6 and 7 when the hour is
// less than 12, otherwise false.
inline bool is_cheap(int day, int hour) {
    // TODO
    return false;
}
