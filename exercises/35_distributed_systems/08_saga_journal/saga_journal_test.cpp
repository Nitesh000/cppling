#include "saga_journal.hpp"

#include <doctest/doctest.h>

#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

struct Crash {};

// Pulls the plug before or after a certain operation.
struct Plug {
    int countdown = -1;
    void point() {
        if (countdown >= 0 && countdown-- == 0) throw Crash{};
    }
};

struct Disk : Journal {
    Plug* plug = nullptr;
    void write(const std::string& line) override {
        if (plug) plug->point();
        lines.push_back(line);
        if (plug) plug->point();
    }
};

struct World {
    Plug plug;
    Disk journal;
    std::set<std::string> booked;
    std::vector<std::string> calls;
    std::set<std::string> impossible;       // these actions fail
    std::map<std::string, int> stubborn;    // these compensations fail so often

    World() { journal.plug = &plug; }

    Step step(const std::string& name) {
        return {name,
                [this, name] {
                    plug.point();
                    calls.push_back("book " + name);
                    if (impossible.contains(name)) return false;
                    booked.insert(name);
                    plug.point();
                    return true;
                },
                [this, name] {
                    plug.point();
                    calls.push_back("cancel " + name);
                    if (stubborn[name] > 0) {
                        --stubborn[name];
                        return false;
                    }
                    booked.erase(name);
                    plug.point();
                    return true;
                }};
    }
    std::vector<Step> trip() { return {step("hotel"), step("flight"), step("car")}; }
};

std::string join(const std::vector<std::string>& lines) {
    std::string out;
    for (const auto& line : lines) out += (out.empty() ? "" : ", ") + line;
    return out;
}

}  // namespace

TEST_CASE("if everything works, all steps run in order") {
    World w;
    CHECK(run_saga(w.trip(), w.journal));
    CHECK(join(w.calls) == "book hotel, book flight, book car");
    CHECK(join(w.journal.lines) == "start hotel, done hotel, start flight, done flight, start car, done car");
}

TEST_CASE("a saga without steps succeeds") {
    World w;
    CHECK(run_saga({}, w.journal));
}

TEST_CASE("after a failure the finished steps are undone, the last one first") {
    World w;
    w.impossible = {"car"};
    CHECK_FALSE(run_saga(w.trip(), w.journal));
    CHECK(join(w.calls) == "book hotel, book flight, book car, cancel flight, cancel hotel");
    CHECK(w.booked.empty());
    CHECK(join(w.journal.lines) ==
          "start hotel, done hotel, start flight, done flight, start car, failed car, undone flight, undone hotel");
}

TEST_CASE("if the first step fails, there is nothing to undo") {
    World w;
    w.impossible = {"hotel"};
    CHECK_FALSE(run_saga(w.trip(), w.journal));
    CHECK(join(w.calls) == "book hotel");
}

TEST_CASE("a compensation is tried again until it works") {
    World w;
    w.impossible = {"car"};
    w.stubborn["flight"] = 4;
    CHECK_FALSE(run_saga(w.trip(), w.journal));
    CHECK(w.booked.empty());
}

TEST_CASE("a compensation that never works needs a human") {
    World w;
    w.impossible = {"car"};
    w.stubborn["flight"] = 5;
    CHECK_THROWS_AS(run_saga(w.trip(), w.journal), std::runtime_error);
    CHECK_FALSE(w.journal.contains("undone flight"));
    CHECK_MESSAGE(w.calls.size() == 3 + 5, "3 bookings and 5 attempts to cancel the flight, but got: " << join(w.calls));
    CHECK_FALSE_MESSAGE(run_saga(w.trip(), w.journal), "somebody fixed the airline, and the saga is started again");
    CHECK(w.booked.empty());
}

TEST_CASE("a finished saga does nothing when it is run again") {
    for (bool possible : {true, false}) {
        CAPTURE(possible);
        World w;
        if (!possible) w.impossible = {"flight"};
        CHECK(run_saga(w.trip(), w.journal) == possible);
        w.calls.clear();
        const auto lines = w.journal.lines;
        CHECK(run_saga(w.trip(), w.journal) == possible);
        CHECK_MESSAGE(w.calls.empty(), "called again: " << join(w.calls));
        CHECK(w.journal.lines == lines);
    }
}

TEST_CASE("it never goes forward again after a failure, even if the step would work now") {
    World w;
    w.journal.lines = {"start hotel", "done hotel", "start flight", "failed flight"};
    w.booked = {"hotel"};
    CHECK_FALSE(run_saga(w.trip(), w.journal));
    CHECK(join(w.calls) == "cancel hotel");
}

TEST_CASE("a crash at any moment leaves all or nothing") {
    for (const std::string impossible : {"", "hotel", "flight", "car"}) {
        for (int moment = 0;; ++moment) {
            CAPTURE(impossible);
            CAPTURE(moment);
            World w;
            if (!impossible.empty()) w.impossible = {impossible};
            w.plug.countdown = moment;
            bool crashed = false;
            std::optional<bool> result;
            while (!result) {
                try {
                    result = run_saga(w.trip(), w.journal);
                } catch (const Crash&) {
                    REQUIRE_MESSAGE(!crashed, "the plug is pulled only once");
                    crashed = true;
                    for (const auto& name : w.booked)
                        CHECK_MESSAGE(w.journal.contains("start " + name), name << " is booked, but the journal knows nothing about it");
                }
            }
            CHECK(*result == impossible.empty());
            CHECK_MESSAGE(w.booked.size() == (impossible.empty() ? 3 : 0), "booked at the end: " << w.booked.size());
            std::map<std::string, int> count;
            for (const auto& call : w.calls) ++count[call];
            int repeated = 0;
            for (const auto& [call, times] : count) repeated += times - 1;
            CHECK_MESSAGE(repeated <= 1, "one crash can make one call necessary again, not more. Calls: " << join(w.calls));
            if (!crashed) break;  // the moment is after the end
        }
    }
}
