#include "observer_signal.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using Sub = Signal<int>::Subscription;

TEST_CASE("listeners are called in the order they subscribed") {
    Signal<int> s;
    std::string log;
    auto a = s.subscribe([&](int n) { log += "a" + std::to_string(n) + " "; });
    auto b = s.subscribe([&](int n) { log += "b" + std::to_string(n) + " "; });
    s.emit(1);
    s.emit(2);
    CHECK(log == "a1 b1 a2 b2 ");
}

TEST_CASE("a subscription ends with its scope") {
    Signal<int> s;
    int calls = 0;
    {
        auto a = s.subscribe([&](int) { ++calls; });
        s.emit(0);
    }
    s.emit(0);
    CHECK(calls == 1);
    CHECK(s.listener_count() == 0);
}

TEST_CASE("unsubscribing twice is harmless") {
    Signal<int> s;
    auto a = s.subscribe([](int) {});
    CHECK(a.active());
    a.unsubscribe();
    CHECK_FALSE(a.active());
    a.unsubscribe();
    CHECK(s.listener_count() == 0);
}

TEST_CASE("a moved subscription keeps listening, the old object is empty") {
    Signal<int> s;
    int calls = 0;
    Sub outer;
    {
        auto inner = s.subscribe([&](int) { ++calls; });
        outer = std::move(inner);
        CHECK_MESSAGE(!inner.active(), "after a move only the new object owns the subscription");
    }
    s.emit(0);
    CHECK_MESSAGE(calls == 1, "the destructor of the moved-from object must not unsubscribe");

    std::vector<Sub> many;
    for (int i = 0; i < 20; ++i) many.push_back(s.subscribe([&](int) { ++calls; }));  // the vector moves its elements around
    calls = 0;
    s.emit(0);
    CHECK(calls == 21);
}

TEST_CASE("assigning over a subscription ends the old one") {
    Signal<int> s;
    std::string log;
    auto a = s.subscribe([&](int) { log += "old"; });
    a = s.subscribe([&](int) { log += "new"; });
    s.emit(0);
    CHECK(log == "new");
    CHECK(s.listener_count() == 1);
}

TEST_CASE("a subscription may live longer than its signal") {
    Sub survivor;
    {
        Signal<int> s;
        survivor = s.subscribe([](int) {});
        CHECK(survivor.active());
    }
    CHECK_MESSAGE(!survivor.active(), "the signal is gone, so nothing is subscribed any more");
    survivor.unsubscribe();
}

TEST_CASE("a listener can unsubscribe itself while it is running") {
    Signal<int> s;
    std::string log;
    std::optional<Sub> once;
    // The captured text is used after unsubscribing: the running function has to stay alive.
    std::string text = "a long text that lives on the heap, inside the listener";
    once = s.subscribe([&once, &log, text](int) {
        once->unsubscribe();
        log += text.substr(0, 6) + " ";
    });
    auto b = s.subscribe([&](int) { log += "b "; });
    s.emit(0);
    s.emit(0);
    CHECK(log == "a long b b ");
}

TEST_CASE("a listener can unsubscribe the next one, which is then skipped") {
    Signal<int> s;
    std::string log;
    Sub b, c;
    auto a = s.subscribe([&](int) { log += "a "; b.unsubscribe(); });
    b = s.subscribe([&](int) { log += "b "; });
    c = s.subscribe([&](int) { log += "c "; });
    s.emit(0);
    CHECK_MESSAGE(log == "a c ", "b was unsubscribed before its turn; got: ", log);
}

TEST_CASE("a listener added during a round waits for the next one") {
    Signal<int> s;
    std::vector<Sub> added;
    int late = 0;
    auto a = s.subscribe([&](int) {
        if (added.size() < 50) added.push_back(s.subscribe([&](int) { ++late; }));
    });
    s.emit(0);
    CHECK_MESSAGE(late == 0, "it was subscribed during this round");
    s.emit(0);
    CHECK(late == 1);
    CHECK(s.listener_count() == 3);
}

TEST_CASE("a signal can be sent again from inside a listener") {
    Signal<int> s;
    std::string log;
    Sub b;
    auto a = s.subscribe([&](int n) {
        log += "a" + std::to_string(n) + " ";
        if (n > 0) s.emit(n - 1);
        else b.unsubscribe();
    });
    b = s.subscribe([&](int n) { log += "b" + std::to_string(n) + " "; });
    s.emit(1);
    CHECK(log == "a1 a0 ");
}

TEST_CASE("a listener may destroy the signal itself") {
    auto s = std::make_unique<Signal<int>>();
    int calls = 0;
    auto a = s->subscribe([&](int) { ++calls; s.reset(); });
    auto b = s->subscribe([&](int) { ++calls; });
    s->emit(0);
    CHECK_MESSAGE(calls == 1, "after the signal is gone, the round is over");
}
