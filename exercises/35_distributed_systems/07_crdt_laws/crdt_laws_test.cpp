// crdt_laws: Data that merges itself
//
// Your notes app works on the phone and on the laptop, also without internet.
// Later both sync. Who wins? With a CRDT (conflict-free replicated data type)
// that question never comes up: the type has a merge function with which all
// copies end up equal, whatever happened. Figma, Apple Notes and Redis
// Enterprise use such types.
//
// The magic lies in three laws. A network delivers messages in any order,
// and sometimes twice, so merging must not care:
//
//     order:       a merge b            ==  b merge a
//     grouping:    (a merge b) merge c  ==  a merge (b merge c)
//     repetition:  a merge b merge b    ==  a merge b
//
// crdt.hpp has four such types: GrowCounter, Counter, Register and ItemSet.
// The code is correct. But somebody will "simplify" it one day.
//
// YOUR TASK: write tests that catch that. The check runs your tests against
// the correct code, where they must pass, and then against several versions
// with a planted bug. Each of those must make at least one test fail. One
// weak test is already there. Don't change crdt.hpp.
//
// Check it:  ./cppling check crdt_laws
// Stuck?     ./cppling hint crdt_laws
#include "crdt.hpp"

#include <doctest/doctest.h>

#include <set>
#include <string>

TEST_CASE("a counter counts") {
    GrowCounter c;
    c.add("phone");
    c.add("phone", 2);
    CHECK(c.value() == 3);
}

// TODO: more tests. For each type ask: what happens if two copies change at
// the same time, and what happens if the same copy is merged twice?
