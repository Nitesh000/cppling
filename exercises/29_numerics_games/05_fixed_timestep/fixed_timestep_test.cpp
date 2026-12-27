#include "fixed_timestep.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <chrono>

using namespace std::chrono_literals;

namespace {
// Jumps up with 10 m/s and remembers how high it came.
struct Jump {
    double height = 0, speed = 10, highest = 0;
    int steps = 0;
    bool same_length = true;

    void step(GameLoop::Time t) {
        ++steps;
        same_length = same_length && t == 10ms;
        const double dt = std::chrono::duration<double>(t).count();
        speed -= 9.81 * dt;
        height += speed * dt;
        highest = std::max(highest, height);
    }
};

double jump_with_frames_of(GameLoop::Time frame) {
    Jump jump;
    GameLoop loop(10ms, 1000, [&](GameLoop::Time t) { jump.step(t); });
    for (GameLoop::Time t{0}; t < 3s; t += frame) loop.frame(frame);
    return jump.highest;
}
}  // namespace

TEST_CASE("every step has the same length") {
    Jump jump;
    GameLoop loop(10ms, 100, [&](GameLoop::Time t) { jump.step(t); });
    loop.frame(25ms);
    CHECK(jump.steps == 2);
    CHECK_MESSAGE(jump.same_length, "the world must only move in steps of 10 ms");
}

TEST_CASE("time that is left over is kept") {
    Jump jump;
    GameLoop loop(10ms, 100, [&](GameLoop::Time t) { jump.step(t); });
    loop.frame(4ms);
    CHECK_MESSAGE(jump.steps == 0, "4 ms are not enough for a step");
    loop.frame(4ms);
    CHECK(jump.steps == 0);
    loop.frame(4ms);
    CHECK_MESSAGE(jump.steps == 1, "12 ms in total are one step");
    loop.frame(8ms);
    CHECK_MESSAGE(jump.steps == 2, "exactly 20 ms in total are two steps");
}

TEST_CASE("everybody jumps equally high") {
    const double fast = jump_with_frames_of(1ms);
    CHECK(jump_with_frames_of(7ms) == fast);
    CHECK(jump_with_frames_of(16'666'667ns) == fast);
    CHECK(jump_with_frames_of(100ms) == fast);
}

TEST_CASE("nothing drifts over a million frames") {
    long steps = 0;
    GameLoop loop(10ms, 100, [&](GameLoop::Time) { ++steps; });
    for (int i = 0; i < 1'000'000; ++i) loop.frame(3'333'333ns);
    CHECK(steps == 333'333);
}

TEST_CASE("blend tells how far the next step is") {
    GameLoop loop(10ms, 100, [](GameLoop::Time) {});
    CHECK(loop.blend() == 0);
    loop.frame(25ms);
    CHECK(loop.blend() == doctest::Approx(0.5));
    loop.frame(16ms);
    CHECK(loop.blend() == doctest::Approx(0.1));
}

TEST_CASE("after a long pause the game doesn't try to catch up") {
    int steps = 0;
    GameLoop loop(10ms, 5, [&](GameLoop::Time) { ++steps; });
    loop.frame(1h);
    CHECK(steps == 5);
    CHECK_MESSAGE(loop.blend() == 0, "the time that is too much should be forgotten");
    loop.frame(10ms);
    CHECK(steps == 6);
}

TEST_CASE("exactly max_steps is not too much") {
    int steps = 0;
    GameLoop loop(10ms, 5, [&](GameLoop::Time) { ++steps; });
    loop.frame(54ms);
    CHECK(steps == 5);
    CHECK(loop.blend() == doctest::Approx(0.4));
}
