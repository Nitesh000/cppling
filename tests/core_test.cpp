#include <doctest/doctest.h>

#include <csignal>
#include <cstdlib>

#include "core/process.hpp"
#include "core/state.hpp"
#include "core/toml.hpp"
#include "helpers.hpp"

using namespace cppling;

TEST_CASE("toml: every kind of value") {
    auto t = toml::parse("a = \"x\\n\\\"y\\\"\" # comment\nb = 'c:\\raw'\nn = 42\nyes = true\nlist = [\"1\", '2',\n  \"3\", ]\nlong = '''\nfirst\nsecond'''\n\n[[item]]\nv = 1\n[[item]]\nv = 2\n");
    CHECK(toml::str(t, "a") == "x\n\"y\"");
    CHECK(toml::str(t, "b") == "c:\\raw");
    CHECK(toml::integer(t, "n") == 42);
    CHECK(toml::boolean(t, "yes"));
    CHECK(toml::strings(t, "list") == std::vector<std::string>{"1", "2", "3"});
    CHECK(toml::str(t, "long") == "first\nsecond");
    REQUIRE(toml::tables(t, "item").size() == 2);
    CHECK(toml::integer(*toml::tables(t, "item")[1], "v") == 2);
    CHECK(toml::str(t, "missing", "fallback") == "fallback");
}

TEST_CASE("toml: mistakes name the line") {
    try {
        toml::parse("a = 1\nb = \n");
        FAIL("no exception");
    } catch (const toml::ParseError& e) {
        CHECK(std::string(e.what()).contains("line 2"));
    }
    CHECK_THROWS(toml::parse("a = \"open\n"));
    CHECK_THROWS(toml::integer(toml::parse("a = \"text\""), "a"));
}

TEST_CASE("course: loads and finds exercises") {
    TempCourse t(TempCourse::exercise("one", "test", "one.hpp") + TempCourse::exercise("oneself", "test", "x.hpp") + TempCourse::exercise("other", "test", "x.hpp"));
    auto c = t.load();
    REQUIRE(c.all.size() == 3);
    CHECK(c.find("one").id == "one");
    CHECK(c.find("3").id == "other");
    CHECK(c.find("oth").id == "other");
    CHECK(c.find("exercises/01_a/01_one/one.hpp").id == "one");
    CHECK(c.find("one").main_file() == "exercises/01_a/01_one/one.hpp");
    CHECK_THROWS_WITH(c.find("nope"), "there is no exercise called 'nope'");
    CHECK_THROWS(c.find("o"));  // fits several
}

TEST_CASE("course: refuses mistakes in the curriculum") {
    CHECK_THROWS(TempCourse(TempCourse::exercise("a", "test", "a.hpp") + TempCourse::exercise("a", "test", "a.hpp")).load());
    CHECK_THROWS(TempCourse(TempCourse::exercise("a", "run", "a.cpp")).load());  // no expect
    CHECK_THROWS(TempCourse(TempCourse::exercise("a", "test", "a.hpp", "typo = 1")).load());
    CHECK_THROWS(TempCourse(TempCourse::exercise("a", "dance", "a.hpp")).load());
}

TEST_CASE("course: reset restores the original and keeps a backup") {
    TempCourse t(TempCourse::exercise("one", "test", "one.hpp"));
    t.file("exercises/01_a/01_one/one.hpp", "original\n");
    auto c = t.load();
    write_originals(c);
    CHECK(originals_diff(c).empty());
    t.file("exercises/01_a/01_one/one.hpp", "changed\n");
    CHECK(originals_diff(c).size() == 1);
    auto backup = reset_exercise(c, *c.all[0]);
    CHECK(read_file(t.root / "exercises/01_a/01_one/one.hpp") == "original\n");
    CHECK(read_file(backup / "one.hpp") == "changed\n");
}

TEST_CASE("process: output, exit code, input and signals") {
    auto r = run_process({"sh", "-c", "cat; echo err >&2; exit 3"}, {.cwd = {}, .input = "hi\n"});
    CHECK(r.exit_code == 3);
    CHECK(r.output == "hi\nerr\n");
    CHECK(run_process({"sh", "-c", "kill -SEGV $$"}).signal == SIGSEGV);
    CHECK(run_process({"cppling-no-such-program"}).not_found);
}

TEST_CASE("process: a timeout stops the program and its children") {
    ProcessOptions o;
    o.timeout = std::chrono::seconds(1);
    auto r = run_process({"sh", "-c", "echo before; sleep 30"}, o);
    CHECK(r.timed_out);
    CHECK(r.output == "before\n");
    CHECK(r.took.count() < 5000);
}

TEST_CASE("process: a background child doesn't keep us waiting") {
    auto r = run_process({"sh", "-c", "sleep 30 & echo done"});
    CHECK(r.ok());
    CHECK(r.output == "done\n");
    CHECK(r.took.count() < 5000);
}

TEST_CASE("process: can be cancelled") {
    cancel_requested = true;
    CHECK_THROWS_AS(run_process({"sleep", "30"}), Cancelled);
    cancel_requested = false;
}

TEST_CASE("state: stores and reads progress") {
    TempCourse t(TempCourse::exercise("one", "test", "x.hpp") + TempCourse::exercise("two", "test", "x.hpp") + TempCourse::exercise("three", "test", "x.hpp"));
    auto c = t.load();
    unsetenv("CPPLING_PROGRESS");
    auto s = State::load(t.root);
    CHECK(s.current_exercise(c).id == "one");
    s.today = "2026-03-01";
    s.update([&](State& n) {
        CHECK(n.mark_solved(*c.all[0]) == 20);
        CHECK(n.mark_solved(*c.all[0]) == 0);
        n.edit("two").hints = 2;
        n.edit("three").peeked = true;
        n.current = "quo\"te\n";
    });
    auto r = State::load(t.root);
    CHECK(r.current == "quo\"te\n");
    CHECK(r.solved("one"));
    CHECK(r.record("one").solved == "2026-03-01");
    CHECK(r.xp() == 20);
    CHECK(r.reward(*c.all[1]) == 16);
    CHECK(r.reward(*c.all[2]) == 10);
    CHECK(r.next_unsolved(c, c.all[0])->id == "two");
    CHECK(r.next_unsolved(c, c.all[2])->id == "two");  // wraps around
}

TEST_CASE("state: two programs don't undo each other") {
    TempCourse t(TempCourse::exercise("one", "test", "x.hpp"));
    auto a = State::load(t.root), b = State::load(t.root);
    a.update([](State& s) { s.edit("one").hints = 1; });
    b.update([](State& s) { s.edit("two").hints = 2; });
    auto r = State::load(t.root);
    CHECK(r.record("one").hints == 1);
    CHECK(r.record("two").hints == 2);
}

TEST_CASE("state: a damaged file is kept and replaced") {
    TempCourse t(TempCourse::exercise("one", "test", "x.hpp"));
    for (auto text : {"{\"current\": \"on", "[1,2]", "", "{}}", "{\"a\": tru}"}) {
        t.file(".cppling/progress.json", text);
        auto s = State::load(t.root);
        CHECK_FALSE(s.warning.empty());
        CHECK(s.records.empty());
        s.update([](State&) {});
        CHECK(State::load(t.root).warning.empty());
    }
    CHECK(read_file(t.root / ".cppling/progress.json.damaged") == "{\"current\": \"on");
    CHECK(fs::exists(t.root / ".cppling/progress.json.damaged5"));
}

TEST_CASE("state: streaks cross months and leap days") {
    CHECK(day_before("2026-03-01") == "2026-02-28");
    CHECK(day_before("2028-03-01") == "2028-02-29");
    CHECK(day_before("2026-01-01") == "2025-12-31");
    State s;
    s.days = {"2026-02-27", "2026-02-28", "2026-03-01"};
    s.today = "2026-03-01";
    CHECK(s.streak() == 3);
    s.today = "2026-03-02";  // today isn't over yet
    CHECK(s.streak() == 3);
    s.today = "2026-03-03";
    CHECK(s.streak() == 0);
}

TEST_CASE("state: ranks") {
    CHECK(rank(0, 200) == "Hello Worlder");
    CHECK(rank(199, 200) == "Library Author");
    CHECK(rank(200, 200) == "Committee Member");
    CHECK(rank(0, 0) == "Hello Worlder");
}
