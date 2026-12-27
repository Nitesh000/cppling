#include "timing_wheel.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <random>
#include <string>
#include <vector>

namespace {
void tick(TimingWheel& wheel, int times) {
    for (int i = 0; i < times; ++i) wheel.tick();
}
}  // namespace

TEST_CASE("a timer fires once, at the right tick") {
    TimingWheel wheel(8);
    int fired = 0;
    wheel.schedule(3, [&] { ++fired; });
    CHECK(wheel.waiting() == 1);
    tick(wheel, 2);
    CHECK_MESSAGE(fired == 0, "too early");
    tick(wheel, 1);
    CHECK(fired == 1);
    CHECK(wheel.waiting() == 0);
    tick(wheel, 20);
    CHECK_MESSAGE(fired == 1, "a timer must not fire again in the next round");
}

TEST_CASE("delays longer than the wheel go round several times") {
    for (std::uint64_t delay : {7, 8, 9, 15, 16, 17, 100}) {
        CAPTURE(delay);
        TimingWheel wheel(8);
        tick(wheel, 5);
        std::uint64_t now = 0, fired_at = 0;
        wheel.schedule(delay, [&] { fired_at = now; });
        for (now = 1; now <= 200; ++now) wheel.tick();
        CHECK(fired_at == delay);
    }
}

TEST_CASE("a delay of 0 means the next tick") {
    TimingWheel wheel(4);
    int fired = 0;
    wheel.schedule(0, [&] { ++fired; });
    CHECK_MESSAGE(fired == 0, "schedule itself never runs the callback");
    tick(wheel, 1);
    CHECK(fired == 1);
}

TEST_CASE("timers of the same tick fire in the order they were scheduled") {
    TimingWheel wheel(4);
    std::string order;
    wheel.schedule(6, [&] { order += 'a'; });
    wheel.schedule(2, [&] { order += 'x'; });
    wheel.schedule(6, [&] { order += 'b'; });
    tick(wheel, 1);
    wheel.schedule(5, [&] { order += 'c'; });
    tick(wheel, 5);
    CHECK(order == "xabc");
}

TEST_CASE("a cancelled timer never fires") {
    TimingWheel wheel(8);
    int fired = 0;
    const auto a = wheel.schedule(2, [&] { fired += 1; });
    const auto b = wheel.schedule(2, [&] { fired += 10; });
    CHECK(a != b);
    CHECK(wheel.cancel(a));
    CHECK_FALSE_MESSAGE(wheel.cancel(a), "it was cancelled already");
    CHECK(wheel.waiting() == 1);
    tick(wheel, 10);
    CHECK(fired == 10);
    CHECK_FALSE_MESSAGE(wheel.cancel(b), "it has fired already");
    CHECK_FALSE(wheel.cancel(123'456));
}

TEST_CASE("a callback can schedule the next timer") {
    TimingWheel wheel(4);
    int beats = 0;
    std::function<void()> beat = [&] {
        ++beats;
        wheel.schedule(4, beat);
    };
    wheel.schedule(4, beat);
    tick(wheel, 3);
    CHECK(beats == 0);
    tick(wheel, 1);
    CHECK_MESSAGE(beats == 1, "the new timer is for 4 ticks later, not for this tick");
    tick(wheel, 36);
    CHECK(beats == 10);
}

TEST_CASE("a callback can cancel a timer of the same tick") {
    TimingWheel wheel(4);
    int fired = 0;
    TimingWheel::Id second = 0;
    bool cancelled = false;
    wheel.schedule(1, [&] { cancelled = wheel.cancel(second); });
    second = wheel.schedule(1, [&] { ++fired; });
    wheel.schedule(1, [&] { fired += 10; });
    tick(wheel, 1);
    CHECK(cancelled);
    CHECK(fired == 10);
    CHECK(wheel.waiting() == 0);
}

TEST_CASE("a callback that cancels itself does no harm") {
    TimingWheel wheel(4);
    TimingWheel::Id self = 0;
    bool result = true;
    self = wheel.schedule(1, [&] { result = wheel.cancel(self); });
    tick(wheel, 1);
    CHECK_FALSE_MESSAGE(result, "it is running, so it is no longer waiting");
}

TEST_CASE("many random timers all fire on time") {
    std::mt19937 rng(5);
    TimingWheel wheel(64);
    std::uint64_t now = 0;
    int wrong = 0, fired = 0, expected = 0;
    std::vector<TimingWheel::Id> ids;
    for (; now < 2'000; ++now) {
        for (int i = 0; i < 5; ++i) {
            const std::uint64_t due = now + 1 + rng() % 500;
            ids.push_back(wheel.schedule(due - now, [&, due] {
                ++fired;
                if (now + 1 != due) ++wrong;
            }));
            ++expected;
        }
        if (wheel.cancel(ids[rng() % ids.size()])) --expected;
        wheel.tick();
    }
    for (; now < 2'600; ++now) wheel.tick();
    CHECK(wrong == 0);
    CHECK(fired == expected);
    CHECK(wheel.waiting() == 0);
}
