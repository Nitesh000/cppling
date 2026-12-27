// canary_gate: The bird in the mine
//
// Miners took a canary with them: if the bird fell silent, there was gas, and they
// had time to leave. A CANARY RELEASE works like that. A few percent of the traffic
// go to servers with the new version. A program compares both groups and decides:
// go on, wait, or go back.
//
//     users --95%--> old version    0.2 % errors, p99 80 ms
//           --5%---> canary         3.1 % errors, p99 85 ms    --> roll back!
//
// (BLUE/GREEN is the simpler cousin: two complete environments, and a switch that
// sends all users to the other one, and back if needed.)
//
// This decision runs at night, without a human. A bug in it either stops good
// releases or lets a broken one through to everybody. So it needs very good tests.
//
// YOUR TASK: read the rules in canary_gate.hpp, and write tests for `judge`. They
// have to pass for the real code. Then cppling plants bugs into it, one after the
// other, and your tests must catch each one. Useful questions:
//   - what happens exactly AT a limit, and one step next to it?
//   - are both groups looked at? Vary the old version, too
//   - which rule wins if two of them apply?
//
//     CHECK((judge({.requests = 1000}, {.requests = 1000}) == Verdict::Promote));
//
// (The double parentheses are needed because doctest can't print a Verdict.)
//
// Check it:  ./cppling check canary_gate
// Stuck?     ./cppling hint canary_gate

#include "canary_gate.hpp"

#include <doctest/doctest.h>

TEST_CASE("a healthy canary is promoted") {
    CHECK((judge({.requests = 10'000, .errors = 10, .p99_ms = 80}, {.requests = 500, .errors = 0, .p99_ms = 82}) == Verdict::Promote));
}

// TODO: more tests
