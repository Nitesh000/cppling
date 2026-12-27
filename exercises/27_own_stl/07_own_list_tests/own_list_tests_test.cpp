// own_list_tests: Test a list, break a list
//
// Whoever builds containers must test them well: thousands of programs will rely on them. This time the container is
// finished, and the tests are missing. own_list.hpp has a doubly linked list like std::list.
//
// A linked structure has INVARIANTS, facts that are true after every operation:
//   - Walking forwards from begin() to end() shows the right values. Walking backwards shows the same ones, reversed.
//   - size() is the number of elements you meet on the way.
//
// A bug in one pointer often shows only in one direction, or only at the next operation. So don't write a few checks per
// test by hand. Write ONE function that checks everything about a list, and call it after each step. For a stack, it
// could look like this:
//
//     void expect(Stack s, std::vector<int> want) {
//         CHECK(s.size() == want.size());
//         for (int w : want) { REQUIRE(!s.empty()); CHECK(s.pop() == w); }
//     }
//
// YOUR TASK: write tests for List. cppling runs them first with the correct list: all of them must pass. Then it plants
// seven bugs, one after the other, and your tests must notice each of them.
// Think about every function, what it returns, positions at the front, in the middle and at the end, empty lists, and
// what remains of the source after a move or a splice.
//
// Check it:  ./cppling check own_list_tests
// Stuck?     ./cppling hint own_list_tests

#include "own_list.hpp"

#include <doctest/doctest.h>

#include <vector>

TEST_CASE("a list keeps its values in order") {
    List<int> list{1, 2, 3};
    std::vector<int> seen;
    for (int value : list) seen.push_back(value);
    CHECK(seen == std::vector<int>{1, 2, 3});
}
