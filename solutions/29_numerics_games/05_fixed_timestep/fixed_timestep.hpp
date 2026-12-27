// fixed_timestep: solution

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
        saved_ += passed;
        for (int i = 0; i < max_steps_ && saved_ >= step_time_; ++i) {
            step_(step_time_);
            saved_ -= step_time_;
        }
        // Still a full step left? Then the computer can't keep up. Trying harder
        // makes the next frame even longer: the "spiral of death". A game that
        // runs slower for a moment is the better choice.
        if (saved_ >= step_time_) saved_ = Time::zero();
    }

    // The part of a step that has been saved up, for drawing between two states:
    //     shown = previous + (current - previous) * blend
    double blend() const {
        return static_cast<double>(saved_.count()) / static_cast<double>(step_time_.count());
    }

private:
    Time step_time_;
    int max_steps_;
    std::function<void(Time)> step_;
    // Whole nanoseconds, not a double: adding 0.016 a million times would drift.
    Time saved_{0};
};

// Used by most engines: Unity calls it FixedUpdate, Godot _physics_process. The
// classic text is "Fix Your Timestep!" by Glenn Fiedler.
