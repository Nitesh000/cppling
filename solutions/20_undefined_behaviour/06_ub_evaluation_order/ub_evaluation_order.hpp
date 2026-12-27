// ub_evaluation_order: solution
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

// GCC evaluates arguments from right to left here, Clang from left to right,
// and both are allowed to. `Booking{machine.take(), machine.take()}` would be
// correct as well, but the next person may "tidy up" the braces.
inline Booking book(TicketMachine& machine) {
    int adult = machine.take();
    int child = machine.take();
    return Booking(adult, child);
}

// The right side runs first, so size() didn't count the new name yet. Before
// C++17 the order was open, and this line gave different numbers on different
// compilers. try_emplace also saves the three separate searches.
inline int number_of(std::map<std::string, int>& numbers, const std::string& name) {
    int next = static_cast<int>(numbers.size()) + 1;
    return numbers.try_emplace(name, next).first->second;
}

// `values[i] = values[++i]` increased i first, and copied each value to itself.
// Never change a variable and use it again in the same expression.
inline void shift_left(std::vector<int>& values) {
    for (std::size_t i = 0; i + 1 < values.size(); ++i) values[i] = values[i + 1];
    if (!values.empty()) values.back() = 0;
}

// && skips its right side when the left one is false. Good for
// `p != nullptr && p->ready()`, bad when the right side has work to do.
inline bool save_all(const std::vector<std::function<bool()>>& documents) {
    bool ok = true;
    for (const auto& save : documents) {
        bool saved = save();
        ok = ok && saved;
    }
    return ok;
}
