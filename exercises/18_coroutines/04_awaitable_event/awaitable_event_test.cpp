#include "awaitable_event.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "job.hpp"

namespace {

Job wait_and_log(Event& event, std::string& log, char name) {
    co_await event;
    log += name;
}

Job relay(Event& first, Event& second, std::string& log) {
    co_await first;
    log += '1';
    second.set();
    log += '2';
}

Job add_two(Sensor& sensor, std::vector<int>& sums) {
    int a = co_await next_value(sensor);
    int b = co_await next_value(sensor);
    sums.push_back(a + b);
}

}  // namespace

TEST_CASE("waiting for an event") {
    Event event;
    std::string log;
    wait_and_log(event, log, 'a');
    CHECK_MESSAGE(log == "", "the event hasn't happened yet, so the coroutine should be stopped");
    event.set();
    CHECK_MESSAGE(log == "a", "set() should resume the coroutine");
}

TEST_CASE("several coroutines wait for the same event") {
    Event event;
    std::string log;
    for (char c : {'a', 'b', 'c'}) wait_and_log(event, log, c);
    CHECK(log == "");
    event.set();
    CHECK_MESSAGE(log == "abc", "all of them, in the order in which they came");
    event.set();
    CHECK_MESSAGE(log == "abc", "a second set() must not resume anybody again");
}

TEST_CASE("an event that has already happened") {
    Event event;
    std::string log;
    event.set();
    wait_and_log(event, log, 'a');
    CHECK_MESSAGE(log == "a", "no reason to wait");
}

TEST_CASE("one event leads to the next") {
    Event first, second;
    std::string log;
    wait_and_log(second, log, 'z');
    relay(first, second, log);
    CHECK(log == "");
    first.set();
    CHECK(log == "1z2");
}

TEST_CASE("a value that comes later") {
    Sensor sensor;
    std::vector<int> sums;
    add_two(sensor, sums);
    sensor.deliver(20);
    CHECK_MESSAGE(sums.empty(), "the second value is still missing");
    sensor.deliver(3);
    CHECK(sums == std::vector<int>{23});
}

TEST_CASE("a value that is there already") {
    Sensor sensor;
    std::vector<int> sums;
    sensor.deliver(5);
    add_two(sensor, sums);  // the first callback comes immediately
    CHECK(sums.empty());
    sensor.deliver(6);
    CHECK(sums == std::vector<int>{11});
}
