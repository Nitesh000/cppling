#include "virtual_event_loop.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <string>

#include "job.hpp"

using namespace std::chrono_literals;

namespace {

// Writes "name@time" after each sleep.
Job tick(EventLoop& loop, std::string& log, char name, std::chrono::milliseconds pause, int times) {
    for (int i = 0; i < times; ++i) {
        co_await loop.sleep(pause);
        log += name + std::string("@") + std::to_string(loop.now().count()) + " ";
    }
}

Job nested(EventLoop& loop, std::string& log) {
    co_await loop.sleep(10ms);
    tick(loop, log, 'n', 5ms, 2);  // starts another job while the loop is running
    log += "started ";
}

Job polite(EventLoop& loop, std::string& log, char name) {
    for (int i = 0; i < 2; ++i) {
        log += name;
        co_await loop.sleep(0ms);
    }
}

int alive = 0;
struct Witness {
    Witness() { ++alive; }
    Witness(const Witness&) = delete;
    ~Witness() { --alive; }
};

Job sleeper(EventLoop& loop) {
    Witness w;
    co_await loop.sleep(1h);
}

}  // namespace

TEST_CASE("a sleeping coroutine") {
    EventLoop loop;
    std::string log;
    tick(loop, log, 'a', 100ms, 1);
    CHECK_MESSAGE(log == "", "it sleeps, and the loop isn't running yet");
    loop.run();
    CHECK(log == "a@100 ");
    CHECK(loop.now() == 100ms);
}

TEST_CASE("two coroutines take turns") {
    EventLoop loop;
    std::string log;
    tick(loop, log, 'a', 30ms, 3);
    tick(loop, log, 'b', 40ms, 2);
    loop.run();
    CHECK(log == "a@30 b@40 a@60 b@80 a@90 ");
}

TEST_CASE("the same time: first come, first served") {
    EventLoop loop;
    std::string log;
    for (char c : {'d', 'a', 'c', 'b'}) tick(loop, log, c, 10ms, 1);
    loop.run();
    CHECK(log == "d@10 a@10 c@10 b@10 ");
}

TEST_CASE("sleep(0ms) lets the others go first") {
    EventLoop loop;
    std::string log;
    polite(loop, log, 'a');
    polite(loop, log, 'b');
    loop.run();
    CHECK(log == "abab");
    CHECK(loop.now() == 0ms);
}

TEST_CASE("a job that starts another job") {
    EventLoop loop;
    std::string log;
    nested(loop, log);
    loop.run();
    CHECK(log == "started n@15 n@20 ");
}

TEST_CASE("run_until") {
    EventLoop loop;
    std::string log;
    tick(loop, log, 'a', 10ms, 5);
    loop.run_until(25ms);
    CHECK(log == "a@10 a@20 ");
    CHECK_MESSAGE(loop.now() == 25ms, "the clock should stand at the time that was asked for");
    log.clear();
    loop.run_until(30ms);
    CHECK_MESSAGE(log == "a@30 ", "a timer that is due exactly at the end belongs to it");
    tick(loop, log, 'b', 3ms, 1);
    log.clear();
    loop.run();
    CHECK(log == "b@33 a@40 a@50 ");
}

TEST_CASE("a year passes in no time") {
    EventLoop loop;
    std::string log;
    tick(loop, log, 'y', 24h * 365, 1);
    loop.run();
    CHECK(loop.now() == 24h * 365);
}

TEST_CASE("the loop destroys coroutines that are still asleep") {
    alive = 0;
    {
        EventLoop loop;
        sleeper(loop);
        sleeper(loop);
        loop.run_until(1min);
        CHECK(alive == 2);
    }
    CHECK_MESSAGE(alive == 0, "the local variables of sleeping coroutines should be destroyed with the loop");
}
