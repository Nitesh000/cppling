// fixed_timestep: The jump that depends on your computer
//
// A game runs in a loop: see how much time has passed, move the world, draw it.
// The simple way moves the world by the time of the last frame:
//
//     fast computer:   |--|--|--|--|--|--|      many small steps
//     slow computer:   |--------|--------|      few big steps
//
// But a simulation with big steps gives different results. Players with a fast
// computer really jumped higher in some famous games. Replays and network games
// break too.
//
// The professional way: the world ALWAYS moves in steps of the same length, for
// example 10 ms. The loop saves up the time of the frames, and spends it in whole
// steps. What is left stays there for the next frame:
//
//     frame of 25 ms, step 10 ms:   |step|step|  5 ms left
//     next frame of 16 ms:          5 + 16 = 21:   |step|step|  1 ms left
//
// YOUR TASK: repair `GameLoop`.
//   - `frame(time)` calls `step_` as often as whole steps fit into the saved time.
//   - After a long pause (a laptop wakes up), it would try to catch up for hours. If
//     more than `max_steps` steps fit, run max_steps and forget ALL the saved
//     time.
//   - The drawing happens between two steps. `blend()` says how far we are on the
//     way to the next one, from 0 up to (not including) 1. In the example: 0.5,
//     then 0.1.
//
// Check it:  ./cppling check fixed_timestep
// Stuck?     ./cppling hint fixed_timestep

#pragma once

#include <chrono>
#include <functional>
#include <utility>

class GameLoop {
public:
    using Time = std::chrono::nanoseconds;

    // `step` moves the world by the given time.
    GameLoop(Time step_time, int max_steps, std::function<void(Time)> step)
        : step_time_(step_time), max_steps_(max_steps), step_(std::move(step)) {}

    void frame(Time passed) {
        step_(passed);
    }

    // The part of a step that has been saved up, for drawing between two states:
    //     shown = previous + (current - previous) * blend
    double blend() const {
        return 0;
    }

private:
    Time step_time_;
    int max_steps_;
    std::function<void(Time)> step_;
};
