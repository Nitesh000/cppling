// return_values: solution

#pragma once

#include <string>
#include <utility>

#include "report.hpp"

// The std::move here was a "pessimisation": it forbids the compiler to build r
// in the caller's place, and forces a move. GCC and Clang even warn about it
// (-Wpessimizing-move).
inline Report daily(int orders) {
    Report r;
    r.add("orders: " + std::to_string(orders));
    if (orders == 0) r.add("a quiet day");
    return r;
}

// One variable, and every return names it. Returning early from a separate
// function or block would work as well. Note that the old version also did the
// work for the full report in a holiday week, only to throw it away.
inline Report weekly(int orders, bool holiday) {
    Report r;
    if (holiday) {
        r.add("closed for holidays");
    } else {
        r.add("weekly report");
        r.add("orders: " + std::to_string(orders));
    }
    return r;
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

// Here std::move is right. e.report is a member and no local variable, so the
// automatic move doesn't apply, and a plain return would copy.
inline Report extract(int orders) {
    Envelope e = pack(orders);
    return std::move(e.report);
}

// To remember: `return local;` without std::move, always. std::move only for
// parts of a local object.
// NRVO is allowed but not promised by the standard. All big compilers do it.
