#include "health_probes_quiz.hpp"

#include "cluster.hpp"

#include <doctest/doctest.h>

static Cluster three(Probes probes) {
    Cluster c;
    c.probes = probes;
    c.pods.resize(3);
    c.run(100);
    return c;
}
static int restarts(const Cluster& c) {
    int n = 0;
    for (auto& p : c.pods) n += p.restarts;
    return n;
}
static int serving(const Cluster& c) {
    int n = 0;
    for (auto& p : c.pods) n += p.gets_traffic;
    return n;
}
static void database(Cluster& c, bool ok) {
    for (auto& p : c.pods) p.database_ok = ok;
}

// The extra parentheses hide the right answer in the failure message.
TEST_CASE("question 1") {
    auto c = three({.startup_grace = 10});
    c.pods[0].process_hangs = true;
    c.run(60);
    CHECK_MESSAGE((answer1 == c.pods[0].restarts), "wrong: what happens to the deadlock when the process is started again?");
}
TEST_CASE("question 2") {
    auto c = three({.live_checks_database = true, .startup_grace = 10});
    database(c, false);
    c.run(60);
    CHECK_MESSAGE((answer2 == static_cast<int>(restarts(c) > 0)), "wrong: what does the platform do after three times no?");
}
TEST_CASE("question 3") {
    auto c = three({.ready_checks_database = true, .startup_grace = 10});
    database(c, false);
    c.run(60);
    CHECK_MESSAGE((answer3 == restarts(c)), "wrong: which of the two probes can kill?");
}
TEST_CASE("question 4") {
    auto c = three({.ready_checks_database = true, .startup_grace = 10});
    database(c, false);
    c.run(60);
    CHECK_MESSAGE((answer4 == serving(c)), "wrong: all pods share the same database, so they all give the same answer");
}
TEST_CASE("question 5") {
    auto c = three({.startup_grace = 10});
    c.pods[1].database_ok = false;
    c.run(60);
    CHECK_MESSAGE((answer5 == static_cast<int>(c.pods[1].gets_traffic)), "wrong: how should the platform know about the problem?");
}
static Cluster fresh(int grace) {
    Cluster c;
    c.probes.startup_grace = grace;
    c.pods.push_back({.warmup = Cluster::restart_warmup});
    return c;
}
TEST_CASE("question 6") {
    auto c = fresh(0);
    bool ever = false;
    for (int i = 0; i < 60; ++i) {
        c.tick();
        ever = ever || c.pods[0].gets_traffic;
    }
    CHECK_MESSAGE((answer6 == static_cast<int>(ever)), "wrong: compare the 5 seconds with the three failures that are allowed");
}
TEST_CASE("question 7") {
    auto c = fresh(10);
    c.run(60);
    CHECK_MESSAGE((answer7 == restarts(c)), "wrong: does the pod finish its warm-up within the grace time?");
}
TEST_CASE("question 8") {
    auto c = three({.ready_checks_database = true, .startup_grace = 10});
    bool lost = false;
    for (int i = 0; i < 20; ++i) {
        database(c, i >= 2);
        c.tick();
        lost = lost || serving(c) < 3;
    }
    CHECK_MESSAGE((answer8 == static_cast<int>(lost)), "wrong: how many failures in a row does it take?");
}
