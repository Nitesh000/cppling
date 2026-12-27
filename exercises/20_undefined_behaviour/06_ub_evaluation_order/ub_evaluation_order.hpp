// ub_evaluation_order: Bug hunt: who goes first?
//
// `f() + g() * h()` multiplies before it adds, but which of the three functions
// RUNS first is a different question. C++ promises less than most people think:
//
//     a && b,  a || b,  c ? x : y     left first, the rest only if needed
//     T{a(), b()}                     with braces: left to right
//     x = y,  x += y                  the RIGHT side first (since C++17)
//     f(a(), b())  or  T(a(), b())    in any order! GCC and Clang differ
//
// So a line should not change something and use it as well. Split it up:
// a variable with a good name costs nothing.
//
// YOUR TASK: each function has a line that relies on the wrong order. Find
// it, and make the order visible.
//
// Check it:  ./cppling check ub_evaluation_order
// Stuck?     ./cppling hint ub_evaluation_order
#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <vector>

struct TicketMachine {
    int next = 1;
    int take() { return next++; }
};

struct Booking {
    int adult;
    int child;
    Booking(int adult_ticket, int child_ticket) : adult(adult_ticket), child(child_ticket) {}
};

// The adult draws a ticket first, then the child.
inline Booking book(TicketMachine& machine) { return Booking(machine.take(), machine.take()); }

// Every new name gets the next number: 1, 2, 3... Known names keep theirs.
inline int number_of(std::map<std::string, int>& numbers, const std::string& name) {
    if (!numbers.contains(name)) numbers[name] = static_cast<int>(numbers.size());
    return numbers[name];
}

// Moves everything one place to the left. The first value disappears, and the
// last place becomes 0.
inline void shift_left(std::vector<int>& values) {
    std::size_t i = 0;
    while (i + 1 < values.size()) values[i] = values[++i];
    if (!values.empty()) values.back() = 0;
}

// Saves all documents, even when one of them fails. True if all worked.
inline bool save_all(const std::vector<std::function<bool()>>& documents) {
    bool ok = true;
    for (const auto& save : documents) ok = ok && save();
    return ok;
}
