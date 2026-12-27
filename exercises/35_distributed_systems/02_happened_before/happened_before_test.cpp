#include "happened_before.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <bit>
#include <map>
#include <string>
#include <vector>

namespace {

// Replays the picture and records both kinds of clock for every event.
struct Event {
    int lamport = 0;
    std::map<char, int> vector;
};

std::map<std::string, Event> replay() {
    const std::vector<std::pair<std::string, std::string>> history{
        {"a1", ""}, {"a2", ""}, {"c1", ""}, {"c2", ""}, {"b1", "a2"}, {"b2", ""}, {"c3", "b2"}, {"a3", "c2"}};
    std::map<std::string, Event> events;
    std::map<char, Event> now;
    for (const auto& [name, cause] : history) {
        Event& here = now[name[0]];
        if (!cause.empty()) {
            here.lamport = std::max(here.lamport, events[cause].lamport);
            for (auto [node, count] : events[cause].vector) here.vector[node] = std::max(here.vector[node], count);
        }
        ++here.lamport;
        ++here.vector[name[0]];
        events[name] = here;
    }
    return events;
}

Relation relation(Event x, Event y) {
    bool less = false, more = false;
    for (char node : {'a', 'b', 'c'}) {
        less |= x.vector[node] < y.vector[node];
        more |= x.vector[node] > y.vector[node];
    }
    return less && more ? Relation::concurrent : less ? Relation::before : Relation::after;
}

bool majority_left(int computers, int crashed) { return 2 * (computers - crashed) > computers; }

// Tries every group of w writers and every group of r readers.
bool always_overlap(unsigned n, int w, int r) {
    for (unsigned writers = 0; writers < (1u << n); ++writers)
        for (unsigned readers = 0; readers < (1u << n); ++readers)
            if (std::popcount(writers) == w && std::popcount(readers) == r && (writers & readers) == 0) return false;
    return true;
}

}  // namespace

TEST_CASE("questions 1 and 2: Lamport clocks") {
    auto e = replay();
    CHECK_MESSAGE((answer1 == e["c3"].lamport), "question 1: wrong. Number the events along the longest path that ends in c3.");
    CHECK_MESSAGE((answer2 == e["a3"].lamport), "question 2: wrong. Which times do A and the message m3 have just before a3?");
}

TEST_CASE("questions 3 to 6: cause and effect") {
    auto e = replay();
    CHECK_MESSAGE((answer3 == relation(e["a1"], e["c3"])), "question 3: wrong. Can you walk from one to the other, only to the right?");
    CHECK_MESSAGE((answer4 == relation(e["a3"], e["c1"])), "question 4: wrong. Read it as \"a3 is ... c1\", in this direction.");
    CHECK_MESSAGE((answer5 == relation(e["b2"], e["a3"])), "question 5: wrong. Look for a path in both directions.");
    bool proof = true;
    for (auto& [_, x] : e)
        for (auto& [_2, y] : e)
            if (x.lamport < y.lamport && relation(x, y) != Relation::before) proof = false;
    CHECK_MESSAGE((answer6 == proof), "question 6: wrong. Compare your answers to the other questions, or look for a pair of events that contradicts you.");
}

TEST_CASE("questions 7 to 9: majorities") {
    int computers = 1;
    while (!majority_left(computers, 2)) ++computers;
    CHECK_MESSAGE((answer7 == computers), "question 7: wrong. A majority is MORE than half of all computers, including the crashed ones.");
    int crashes = 0;
    while (majority_left(6, crashes + 1)) ++crashes;
    CHECK_MESSAGE((answer8 == crashes), "question 8: wrong. First work out how many of the 6 make a majority.");
    int readers = 1;
    while (!always_overlap(5, 2, readers)) ++readers;
    CHECK_MESSAGE((answer9 == readers), "question 9: wrong. Imagine that you are unlucky and ask the computers without the new copy first.");
}
