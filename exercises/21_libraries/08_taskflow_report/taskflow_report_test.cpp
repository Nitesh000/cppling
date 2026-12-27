#include "taskflow_report.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <map>
#include <mutex>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

// Notes when each step started and ended.
class Diary {
public:
    void write(const std::string& event) {
        std::scoped_lock lock(m_);
        events_.push_back(event);
    }
    int position(const std::string& event) const {
        std::scoped_lock lock(m_);
        auto it = std::ranges::find(events_, event);
        return it == events_.end() ? -1 : static_cast<int>(it - events_.begin());
    }

private:
    mutable std::mutex m_;
    std::vector<std::string> events_;
};

// Two steps meet here. False if the other one doesn't come within the limit.
class MeetingPoint {
public:
    bool meet() {
        std::unique_lock lock(m_);
        ++here_;
        cv_.notify_all();
        return cv_.wait_for(lock, std::chrono::seconds(3), [&] { return here_ >= 2; });
    }

private:
    std::mutex m_;
    std::condition_variable cv_;
    int here_ = 0;
};

Steps recorded(Diary& diary) {
    auto step = [&diary](std::string name) {
        return [&diary, name] {
            diary.write("start " + name);
            diary.write("end " + name);
        };
    };
    return {step("load_users"), step("load_orders"), step("merge"), step("statistics"), step("charts"), step("publish")};
}

}  // namespace

TEST_CASE("no step starts before the steps it needs have ended") {
    tf::Executor executor(4);
    for (int round = 0; round < 50; ++round) {
        Diary diary;
        run_report(executor, recorded(diary));
        const std::vector<std::pair<std::string, std::string>> arrows{
            {"load_users", "merge"}, {"load_orders", "merge"},    {"merge", "statistics"},
            {"merge", "charts"},     {"statistics", "publish"}, {"charts", "publish"}};
        for (const auto& [first, second] : arrows) {
            CAPTURE(round);
            CAPTURE(first);
            CAPTURE(second);
            REQUIRE_MESSAGE(diary.position("start " + second) >= 0, "this step never ran, or the report didn't wait for it");
            REQUIRE(diary.position("end " + first) < diary.position("start " + second));
        }
    }
}

TEST_CASE("both files are loaded at the same time") {
    tf::Executor executor(4);
    Diary diary;
    MeetingPoint point;
    bool users = false, orders = false;
    Steps steps = recorded(diary);
    steps.load_users = [&] { users = point.meet(); };
    steps.load_orders = [&] { orders = point.meet(); };
    run_report(executor, steps);
    CHECK_MESSAGE((users && orders), "load_users and load_orders were never running together");
}

TEST_CASE("statistics and charts are made at the same time") {
    tf::Executor executor(4);
    Diary diary;
    MeetingPoint point;
    bool statistics = false, charts = false;
    Steps steps = recorded(diary);
    steps.statistics = [&] { statistics = point.meet(); };
    steps.charts = [&] { charts = point.meet(); };
    run_report(executor, steps);
    CHECK_MESSAGE((statistics && charts), "statistics and charts were never running together");
}

TEST_CASE("a failing step reaches the caller, and nothing is published") {
    tf::Executor executor(4);
    Diary diary;
    Steps steps = recorded(diary);
    steps.merge = [] { throw std::runtime_error("the files don't fit together"); };
    CHECK_THROWS_WITH_AS(run_report(executor, steps), "the files don't fit together", std::runtime_error);
    CHECK(diary.position("start publish") == -1);
}
