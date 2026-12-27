#include "lazy_task.hpp"

#include <doctest/doctest.h>

#include <coroutine>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace {

// Stops a coroutine until the test opens the gate.
struct Gate {
    std::coroutine_handle<> waiting{};
    bool await_ready() { return false; }
    void await_suspend(std::coroutine_handle<> h) { waiting = h; }
    void await_resume() {}
    void open() { std::exchange(waiting, {}).resume(); }
};

Task<int> number(int n, int& started) {
    ++started;
    co_return n;
}

Task<int> sum(int& started) {
    int a = co_await number(30, started);
    int b = co_await number(12, started);
    co_return a + b;
}

Task<int> fails() {
    throw std::runtime_error("no luck");
    co_return 1;
}

Task<std::string> careful() {
    try {
        co_await fails();
        co_return "fine";
    } catch (const std::runtime_error& e) {
        co_return std::string("caught: ") + e.what();
    }
}

Task<int> not_careful() { co_return co_await fails() + 1; }

Task<int> behind(Gate& gate, int n) {
    co_await gate;
    co_return n;
}

Task<int> doubled(Gate& gate) {
    int n = co_await behind(gate, 21);
    co_return 2 * n;
}

// The tests with a gate only make sense for lazy tasks.
bool tasks_are_lazy() {
    int started = 0;
    auto t = number(1, started);
    return started == 0;
}

Task<std::unique_ptr<int>> box() { co_return std::make_unique<int>(5); }

}  // namespace

TEST_CASE("a task is lazy") {
    int started = 0;
    auto t = number(7, started);
    CHECK_MESSAGE(started == 0, "nothing should run before start()");
    CHECK_FALSE(t.done());
    t.start();
    CHECK(started == 1);
    REQUIRE(t.done());
    CHECK(t.result() == 7);
}

TEST_CASE("a task awaits other tasks") {
    int started = 0;
    auto t = sum(started);
    CHECK(started == 0);
    t.start();
    CHECK(started == 2);
    REQUIRE(t.done());
    CHECK(t.result() == 42);
}

TEST_CASE("exceptions pass through co_await") {
    auto a = careful();
    a.start();
    REQUIRE(a.done());
    CHECK(a.result() == "caught: no luck");
    auto b = not_careful();
    b.start();
    REQUIRE(b.done());
    CHECK_THROWS_AS((void)b.result(), std::runtime_error);
}

TEST_CASE("a task that has to wait") {
    REQUIRE_MESSAGE(tasks_are_lazy(), "make tasks lazy first: nothing should run before start()");
    Gate gate;
    auto t = doubled(gate);
    t.start();
    CHECK_FALSE_MESSAGE(t.done(), "the inner task is waiting, so the outer one can't be finished");
    REQUIRE(gate.waiting);
    gate.open();
    REQUIRE_MESSAGE(t.done(), "when the inner task ends, it should resume the outer one");
    CHECK(t.result() == 42);
}

TEST_CASE("a task that is never started, and one that never ends, are cleaned up") {
    REQUIRE_MESSAGE(tasks_are_lazy(), "make tasks lazy first: nothing should run before start()");
    int started = 0;
    { auto t = sum(started); }
    CHECK(started == 0);
    Gate gate;
    auto t = doubled(gate);
    t.start();
    // t is destroyed while the inner task waits. AddressSanitizer reports frames that nobody frees.
}

TEST_CASE("results and tasks can be moved") {
    auto t = box();
    auto u = std::move(t);
    u.start();
    REQUIRE(u.done());
    auto p = u.result();
    REQUIRE(p != nullptr);
    CHECK(*p == 5);
    CHECK_MESSAGE(!std::is_copy_constructible_v<Task<int>>, "two copies would destroy the same frame twice");
}
