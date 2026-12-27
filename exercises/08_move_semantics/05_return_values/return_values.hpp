// return_values: Don't help the compiler
//
// Returning a big object by value looks expensive. It isn't. The compiler builds
// a local variable directly in the place where the caller wants the result:
//
//     Poem write() {
//         Poem p;             // p IS already the caller's variable
//         p.add("Roses are red");
//         return p;           // no copy and no move
//     }
//
// This is called NRVO, "named return value optimisation". It works when all
// return statements name the same local variable. If it isn't possible, `return
// p;` still moves by itself.
//
// But it looks only at the plain name of a local variable. `return
// std::move(p);` is no plain name, and `return box.poem;` is not a variable but
// a part of one.
//
// YOUR TASK: a Report counts its copies and moves. Reach the budgets:
//
//     daily       0 copies, 0 moves
//     weekly      0 copies, 0 moves, for both kinds of week
//     extract     0 copies, 1 move
//
// The results stay the same. Don't change report.hpp.
//
// Check it:  ./cppling check return_values
// Stuck?     ./cppling hint return_values

#pragma once

#include <string>
#include <utility>

#include "report.hpp"

inline Report daily(int orders) {
    Report r;
    r.add("orders: " + std::to_string(orders));
    if (orders == 0) r.add("a quiet day");
    return std::move(r);
}

// In a holiday week there is only a short note.
inline Report weekly(int orders, bool holiday) {
    Report full;
    full.add("weekly report");
    full.add("orders: " + std::to_string(orders));

    Report note;
    note.add("closed for holidays");

    if (holiday) return note;
    return full;
}

struct Envelope {
    std::string address;
    Report report;
};

inline Envelope pack(int orders) {
    Envelope e;
    e.address = "boss@example.com";
    e.report.add("orders: " + std::to_string(orders));
    return e;
}

// The report from a packed envelope. The envelope itself isn't needed.
inline Report extract(int orders) {
    Envelope e = pack(orders);
    return e.report;
}
