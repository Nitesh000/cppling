#include "checkpoint_release_pipeline.hpp"

#include <doctest/doctest.h>

#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

const std::vector<Step> pipeline{{"deploy", {"package"}}, {"package", {"test", "sanitizers"}}, {"sanitizers", {"build"}},
                                 {"test", {"build"}},     {"docs", {}},                         {"build", {}}};

std::string waves(const std::vector<Step>& steps) {
    std::string out;
    try {
        for (auto& w : plan(steps)) {
            for (auto& s : w) out += s + " ";
            out += "| ";
        }
    } catch (const std::invalid_argument& e) {
        return e.what();
    }
    return out;
}

// Runs the steps. Those in `bad` fail as often as the number says.
struct Machine {
    std::map<std::string, int> bad;
    std::string log;
    std::string run(const std::vector<Step>& steps) {
        auto result = ::run(steps, [this](const std::string& s) {
            log += s + " ";
            if (bad[s] > 0) {
                --bad[s];
                if (s == "explode") throw std::runtime_error("boom");
                return false;
            }
            return true;
        });
        std::string out;
        for (auto& [name, status] : result) out += name + (status == Status::Passed ? "+ " : status == Status::Failed ? "- " : "o ");
        return out;
    }
};

struct Cloud : Target {
    std::string log;
    int sick_at = -1, shift_throws_at = -1, broken_rollbacks = 0;
    bool health_throws = false;
    int now = 0;
    void shift(int percent) override {
        log += std::to_string(percent) + " ";
        if (percent == shift_throws_at) throw std::runtime_error("API error");
        if (percent == 0 && broken_rollbacks-- > 0) throw std::runtime_error("API error");
        now = percent;
    }
    bool healthy() override {
        log += "h ";
        if (now != sick_at) return true;
        if (health_throws) throw std::runtime_error("no metrics");
        return false;
    }
};

}  // namespace

TEST_CASE("1. plan: waves, sorted by name") {
    CHECK(waves(pipeline) == "build docs | sanitizers test | package | deploy | ");
    CHECK(waves({}) == "");
    CHECK_MESSAGE(waves({{"c", {"a", "b"}}, {"b", {"a"}}, {"a", {}}}) == "a | b | c | ", "c needs a and b, so it waits for the later one");
    CHECK(waves({{"b", {"a", "a"}}, {"a", {}}}) == "a | b | ");
}

TEST_CASE("1. plan: mistakes in the pipeline") {
    CHECK(waves({{"a", {"zzz"}}, {"b", {}}, {"b", {}}}) == "duplicate step \"b\"");
    CHECK(waves({{"a", {"b"}}, {"b", {"a", "zzz"}}}) == "step \"b\" needs unknown \"zzz\"");
    CHECK(waves({{"ok", {}}, {"y", {"x"}}, {"x", {"y", "ok"}}}) == "circle: \"x\", \"y\"");
    CHECK(waves({{"self", {"self"}}}) == "circle: \"self\"");
    CHECK_MESSAGE(waves({{"after", {"x"}}, {"x", {"x"}}}) == "circle: \"after\", \"x\"", "what needs a circle can't run either");
}

TEST_CASE("2. run: everything in the right order") {
    Machine m;
    CHECK(m.run(pipeline) == "build+ deploy+ docs+ package+ sanitizers+ test+ ");
    CHECK(m.log == "build docs sanitizers test package deploy ");
}

TEST_CASE("2. run: what depends on a failure is skipped, the rest goes on") {
    Machine m;
    m.bad = {{"sanitizers", 1}};
    CHECK(m.run(pipeline) == "build+ deployo docs+ packageo sanitizers- test+ ");
    CHECK(m.log == "build docs sanitizers test ");
}

TEST_CASE("2. run: retries") {
    Machine m;
    m.bad = {{"flaky", 2}, {"hopeless", 9}, {"explode", 1}};
    CHECK(m.run({{"flaky", {}, 2}, {"hopeless", {}, 1}, {"explode", {}, 1}, {"last", {"explode"}}}) == "explode+ flaky+ hopeless- last+ ");
    CHECK(m.log == "explode explode flaky flaky flaky hopeless hopeless last ");
    Machine n;
    n.bad = {{"explode", 1}};
    CHECK_MESSAGE(n.run({{"explode", {}}}) == "explode- ", "an exception is a failure");
}

TEST_CASE("2. run: a broken pipeline doesn't even start") {
    Machine m;
    CHECK_THROWS_AS(m.run({{"a", {}}, {"b", {"b"}}}), std::invalid_argument);
    CHECK(m.log == "");
}

TEST_CASE("3. rollout: stage by stage") {
    Cloud c;
    CHECK(rollout(c, {1, 10, 50, 100}));
    CHECK(c.log == "1 h 10 h 50 h 100 h ");
}

TEST_CASE("3. rollout: back to zero if it isn't healthy") {
    Cloud c;
    c.sick_at = 10;
    CHECK_FALSE(rollout(c, {1, 10, 100}));
    CHECK(c.log == "1 h 10 h 0 ");
    CHECK(c.now == 0);
    Cloud d;
    d.sick_at = 100;
    d.health_throws = true;
    CHECK_FALSE_MESSAGE(rollout(d, {50, 100}), "no metrics means: we don't know, so go back");
    CHECK(d.log == "50 h 100 h 0 ");
    Cloud e;
    e.shift_throws_at = 50;
    CHECK_FALSE(rollout(e, {50, 100}));
    CHECK(e.log == "50 0 ");
}

TEST_CASE("3. rollout: the way back is tried three times") {
    Cloud c;
    c.sick_at = 1;
    c.broken_rollbacks = 2;
    CHECK_FALSE(rollout(c, {1, 100}));
    CHECK(c.log == "1 h 0 0 0 ");
    CHECK(c.now == 0);
    Cloud d;
    d.sick_at = 1;
    d.broken_rollbacks = 99;
    CHECK_THROWS_WITH_AS(rollout(d, {1, 100}), "rollback failed", std::runtime_error);
    CHECK(d.log == "1 h 0 0 0 ");
}

TEST_CASE("3. rollout: strange stages are refused before anything happens") {
    for (const std::vector<int>& bad : std::vector<std::vector<int>>{{}, {1, 10}, {10, 10, 100}, {50, 10, 100}, {0, 100}, {-5, 100}, {100, 101}}) {
        Cloud c;
        CHECK_THROWS_AS(rollout(c, bad), std::invalid_argument);
        CHECK(c.log == "");
    }
}
