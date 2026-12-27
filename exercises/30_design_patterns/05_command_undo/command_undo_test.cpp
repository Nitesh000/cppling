#include "command_undo.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

static void insert(History& h, std::size_t at, const char* what) { h.run(std::make_unique<Insert>(at, what)); }
static void erase(History& h, std::size_t at, std::size_t n) { h.run(std::make_unique<Erase>(at, n)); }

TEST_CASE("erase gives back exactly what it took") {
    std::string t = "hello world";
    Erase e(5, 3);
    e.apply(t);
    CHECK(t == "hellorld");
    e.revert(t);
    CHECK(t == "hello world");
}

TEST_CASE("erase takes less when the text ends earlier") {
    std::string t = "hello";
    Erase e(3, 100);
    e.apply(t);
    CHECK(t == "hel");
    e.revert(t);
    CHECK(t == "hello");
}

TEST_CASE("the same erase can be applied to a different text the next time") {
    std::string t = "abcdef", u = "uvwxyz";
    Erase e(1, 2);
    e.apply(t);
    e.revert(t);
    e.apply(u);
    e.revert(u);
    CHECK(t == "abcdef");
    CHECK(u == "uvwxyz");
}

TEST_CASE("undo and redo walk through the changes") {
    std::string t;
    History h(t);
    insert(h, 0, "one ");
    insert(h, 4, "two ");
    erase(h, 0, 4);
    CHECK(t == "two ");
    CHECK(h.undo_steps() == 3);
    CHECK(h.undo());
    CHECK(t == "one two ");
    CHECK(h.undo());
    CHECK(t == "one ");
    CHECK(h.redo_steps() == 2);
    CHECK(h.redo());
    CHECK(h.redo());
    CHECK(t == "two ");
    CHECK_MESSAGE(!h.redo(), "there is nothing left to redo");
}

TEST_CASE("nothing to undo is not an error") {
    std::string t = "x";
    History h(t);
    CHECK_FALSE(h.undo());
    CHECK_FALSE(h.redo());
    CHECK(t == "x");
}

TEST_CASE("a new change throws the old future away") {
    std::string t;
    History h(t);
    insert(h, 0, "a ");
    insert(h, 2, "b ");
    h.undo();
    insert(h, 2, "c ");
    CHECK(t == "a c ");
    CHECK(h.redo_steps() == 0);
    CHECK_FALSE(h.redo());
    h.undo();
    CHECK(t == "a ");
}

TEST_CASE("typed letters are one step for each word") {
    std::string t;
    History h(t);
    for (char c : std::string("hi you")) insert(h, t.size(), std::string(1, c).c_str());
    CHECK(t == "hi you");
    CHECK(h.undo_steps() == 2);
    h.undo();
    CHECK(t == "hi ");
    h.undo();
    CHECK(t == "");
    h.redo();
    CHECK(t == "hi ");
}

TEST_CASE("nothing is merged directly after an undo") {
    std::string t;
    History h(t);
    insert(h, 0, "ab");
    erase(h, 0, 1);
    h.undo();
    insert(h, 2, "c");
    CHECK(t == "abc");
    CHECK_MESSAGE(h.undo_steps() == 2, "the undo was a clear break, so \"c\" is its own step");
    h.undo();
    CHECK(t == "ab");
    h.redo();
    insert(h, 3, "d");
    CHECK_MESSAGE(h.undo_steps() == 2, "\"c\" was just redone, so \"d\" continues it");
}

TEST_CASE("the oldest steps are forgotten") {
    std::string t;
    History h(t, 3);
    for (const char* w : {"a ", "b ", "c ", "d ", "e "}) insert(h, t.size(), w);
    CHECK(h.undo_steps() == 3);
    while (h.undo()) {}
    CHECK(t == "a b ");
    CHECK(h.redo_steps() == 3);
}

TEST_CASE("a command that fails leaves no trace") {
    struct Broken : Command {
        void apply(std::string&) override { throw std::runtime_error("no"); }
        void revert(std::string&) override {}
    };
    std::string t;
    History h(t);
    insert(h, 0, "a ");
    insert(h, 2, "b ");
    h.undo();
    CHECK_THROWS_AS(h.run(std::make_unique<Broken>()), std::runtime_error);
    CHECK(h.undo_steps() == 1);
    CHECK_MESSAGE(h.redo_steps() == 1, "nothing changed, so the redo is still valid");
}

TEST_CASE("a thousand random changes can all be undone and redone") {
    std::mt19937 rng(7);
    std::string t = "start";
    History h(t, 100'000);
    for (int i = 0; i < 1000; ++i) {
        std::size_t at = rng() % (t.size() + 1);
        if (rng() % 2) insert(h, at, rng() % 2 ? "xy" : "z ");
        else erase(h, at, rng() % 4);
        if (rng() % 5 == 0) h.undo();
    }
    const std::string end = t;
    while (h.undo()) {}
    CHECK(t == "start");
    while (h.redo()) {}
    CHECK(t == end);
}
