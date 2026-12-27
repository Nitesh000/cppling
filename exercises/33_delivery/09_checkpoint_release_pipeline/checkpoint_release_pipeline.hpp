// checkpoint_release_pipeline: Checkpoint: from a commit to all users
//
// Now you write the machine that delivers. A PIPELINE is a graph: each step says
// which others have to be done before it ("needs"). What isn't connected could run
// at the same time.
//
//          +--> test --------+
//     build                  +--> package --> deploy
//          +--> sanitizers --+
//
// Then the new version goes out in stages, and it goes back by itself if it isn't
// healthy. All real work is done by functions that you get, so nothing has to be
// installed.
//
// YOUR TASK:
//
// 1. plan(steps): the steps in "waves". The first wave has all steps that need
//    nothing, the next one all steps whose needs are done by then, and so on. Each
//    wave is sorted by name. Throws std::invalid_argument with the text
//        duplicate step "x"
//        step "x" needs unknown "y"
//        circle: "x", "y"          all steps that can't run, sorted
//    If there are several mistakes, report the first kind in this list, and of that
//    the first one in the order of the steps
//
// 2. run(steps, execute): runs the steps wave by wave, in the order of the plan.
//    execute(name) returns false if it failed. Then all steps that need it, directly
//    or through others, are Skipped, but all others still run. A step with
//    `retries` is tried up to that many times more. An exception from execute is a
//    failure as well. The result has a Status for each step
//
// 3. rollout(target, stages): stages are percentages, such as {1, 10, 50, 100}. For
//    each one: target.shift(percent), then target.healthy(). If it isn't healthy, or
//    one of them throws: target.shift(0), and the result is false. If the shift back
//    throws, try it again, up to 3 times in total. If that fails too, throw
//    std::runtime_error("rollback failed"): now a human is needed
//    The stages must go up strictly and end with 100, otherwise throw
//    std::invalid_argument before anything happens
//
// Check it:  ./cppling check checkpoint_release_pipeline
// Stuck?     ./cppling hint checkpoint_release_pipeline

#pragma once

#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

struct Step {
    std::string name;
    std::vector<std::string> needs;
    int retries = 0;
};

enum class Status { Passed, Failed, Skipped };

struct Target {
    virtual ~Target() = default;
    virtual void shift(int percent) = 0;  // how much of the traffic the new version gets
    virtual bool healthy() = 0;
};

inline std::vector<std::vector<std::string>> plan(const std::vector<Step>& steps) {
    // TODO
    return {};
}

inline std::map<std::string, Status> run(const std::vector<Step>& steps, const std::function<bool(const std::string&)>& execute) {
    // TODO
    return {};
}

inline bool rollout(Target& target, const std::vector<int>& stages) {
    // TODO
    return false;
}
