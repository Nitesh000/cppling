// risk_tests: Tests that are worth millions
//
// On 1 August 2012, the trading firm Knight Capital installed new software. An old
// piece of code woke up and sent wrong orders, millions of them. After 45 minutes the
// firm had lost more than 400 million dollars, and with it its independence.
//
// So every order goes through a RISK CHECK first: is the quantity reasonable, is the
// price near the market, do we own too much already? Laws demand it as well. If this
// code has a bug, nobody notices, until the day it is needed.
//
// Read risk.hpp. The comment above `check_order` is the specification.
//
// Two tricks for this kind of code:
//   - Test every limit twice: the last value that is allowed, and the first that
//     isn't.
//   - Change ONE thing at a time. Start from an order that is fine, and use Limits that
//     keep the other checks out of the way.
//
// YOUR TASK: write tests that pass for the real code and catch every planted bug. Don't
// change risk.hpp.
//
// Check it:  ./cppling check risk_tests
// Stuck?     ./cppling hint risk_tests

#include "risk.hpp"

#include <doctest/doctest.h>

#include <cstdint>

TEST_CASE("a normal order passes") {
    CHECK((check_order({true, 10, 1'000}, 0, 1'000, Limits{}) == Verdict::ok));
}

// TODO: more tests
