#include "checkpoint_async.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <chrono>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std::chrono_literals;

namespace {

using Texts = std::vector<std::string>;

Task<> read_all(EventLoop& loop, Channel<std::string>& ch, std::string& log, std::string name) {
    while (auto v = co_await ch.receive()) log += name + *v + "@" + std::to_string(loop.now().count()) + " ";
    log += name + "end ";
}

Task<> send_slowly(EventLoop& loop, Channel<std::string>& ch, Texts texts) {
    for (auto& t : texts) {
        co_await loop.sleep(10ms);
        ch.send(t);
    }
    co_await loop.sleep(10ms);
    ch.close();
}

Task<> read_one(Channel<int>& ch, std::vector<int>& got) { got.push_back((co_await ch.receive()).value_or(-1)); }

// Takes n milliseconds. Negative numbers fail.
Task<std::string> work(EventLoop& loop, int n) {
    co_await loop.sleep(std::chrono::milliseconds(n < 0 ? -n : n));
    if (n < 0) throw std::runtime_error("failed: " + std::to_string(n));
    co_return "done " + std::to_string(n);
}

Task<std::string> message_of(Task<Texts> task) {
    try {
        co_await task;
        co_return "no exception";
    } catch (const std::runtime_error& e) {
        co_return e.what();
    }
}

}  // namespace

TEST_CASE("channel: values that are there already") {
    EventLoop loop;
    Channel<std::string> ch(loop);
    std::string log;
    ch.send("a");
    ch.send("b");
    ch.close();
    loop.spawn(read_all(loop, ch, log, ""));
    loop.run();
    CHECK_MESSAGE(log == "a@0 b@0 end ", "values that were sent before close() are still delivered, in order");
    CHECK(loop.unfinished() == 0);
}

TEST_CASE("channel: the reader waits") {
    EventLoop loop;
    Channel<std::string> ch(loop);
    std::string log;
    loop.spawn(read_all(loop, ch, log, ""));
    loop.spawn(send_slowly(loop, ch, {"a", "b", "c"}));
    loop.run();
    CHECK(log == "a@10 b@20 c@30 end ");
    CHECK_MESSAGE(loop.unfinished() == 0, "somebody is still waiting. Did close() wake up the reader?");
}

TEST_CASE("channel: the one who waits longest is served first") {
    EventLoop loop;
    Channel<int> ch(loop);
    std::vector<int> first, second, third;
    loop.spawn(read_one(ch, first));
    loop.spawn(read_one(ch, second));
    loop.spawn(read_one(ch, third));
    loop.run();
    CHECK_MESSAGE(loop.unfinished() == 3, "nothing was sent, so all three should be waiting");
    ch.send(1);
    ch.send(2);
    // A latecomer must not get a value that was meant for somebody who was waiting before.
    std::vector<int> late;
    loop.spawn(read_one(ch, late));
    loop.run();
    CHECK(first == std::vector<int>{1});
    CHECK(second == std::vector<int>{2});
    CHECK(third.empty());
    CHECK(late.empty());
    ch.close();
    loop.run();
    CHECK_MESSAGE(third == std::vector<int>{-1}, "close() should wake up everybody, with nothing");
    CHECK_MESSAGE(late == std::vector<int>{-1}, "close() should wake up everybody, with nothing");
}

TEST_CASE("when_all: at the same time, results in order") {
    EventLoop loop;
    std::vector<Task<std::string>> tasks;
    for (int n : {30, 10, 20}) tasks.push_back(work(loop, n));
    auto r = run_task(loop, when_all(loop, std::move(tasks)));
    REQUIRE_MESSAGE(r.has_value(), "when_all never finished");
    const Texts expected{"done 30", "done 10", "done 20"};
    CHECK(*r == expected);
    CHECK_MESSAGE(loop.now() == 30ms, "together they take as long as the longest one, not the sum");
}

TEST_CASE("when_all: nothing to wait for") {
    EventLoop loop;
    auto r = run_task(loop, when_all(loop, std::vector<Task<int>>{}));
    REQUIRE(r.has_value());
    CHECK(r->empty());
}

TEST_CASE("when_all: one fails") {
    EventLoop loop;
    std::vector<Task<std::string>> tasks;
    for (int n : {40, -20, 5, -10}) tasks.push_back(work(loop, n));
    auto r = run_task(loop, message_of(when_all(loop, std::move(tasks))));
    REQUIRE_MESSAGE(r.has_value(), "when_all never finished");
    CHECK_MESSAGE(*r == "failed: -20", "the first in the list counts, not the first in time");
    CHECK_MESSAGE(loop.now() == 40ms, "it should wait for the others before it throws");
    CHECK(loop.unfinished() == 0);
}

TEST_CASE("map_limited: never more than the limit, and never idle") {
    EventLoop loop;
    int active = 0, most = 0;
    auto f = [&](int n) { return [](EventLoop& l, int& now, int& max, int ms) -> Task<std::string> {
        max = std::max(max, ++now);
        auto text = co_await work(l, ms);
        --now;
        co_return text;
    }(loop, active, most, n); };
    // Two workers: 50 | 10, 10, 10, 20 next to it. That makes 50 ms. In fixed groups of two it would take 80.
    auto r = run_task(loop, map_limited<std::string, int>(loop, {50, 10, 10, 10, 20}, 2, f));
    REQUIRE_MESSAGE(r.has_value(), "map_limited never finished");
    const Texts expected{"done 50", "done 10", "done 10", "done 10", "done 20"};
    CHECK(*r == expected);
    CHECK_MESSAGE(most == 2, "exactly 2 should run side by side");
    CHECK_MESSAGE(loop.now() == 50ms, "a new one should start as soon as one ends");
}

TEST_CASE("map_limited: a hundred downloads") {
    EventLoop loop;
    std::vector<int> inputs(100, 7);
    auto r = run_task(loop, map_limited<std::string, int>(loop, inputs, 10, [&](int n) { return work(loop, n); }));
    REQUIRE(r.has_value());
    CHECK(r->size() == 100);
    CHECK(loop.now() == 70ms);
    auto none = run_task(loop, map_limited<std::string, int>(loop, {}, 10, [&](int n) { return work(loop, n); }));
    REQUIRE(none.has_value());
    CHECK(none->empty());
}

TEST_CASE("map_limited: a failure doesn't stop the others") {
    EventLoop loop;
    int calls = 0;
    auto f = [&](int n) {
        ++calls;
        return work(loop, n);
    };
    auto r = run_task(loop, message_of(map_limited<std::string, int>(loop, {10, -10, 10, -5, 10}, 2, f)));
    REQUIRE(r.has_value());
    CHECK(*r == "failed: -10");
    CHECK(calls == 5);
}
