// taskflow_report: Draw the work as a graph
//
// Some steps of a job depend on others, some could run at the same time. With
// plain threads you would need futures and latches for that. With Taskflow you
// describe the graph, and an executor (a thread pool) runs it:
//
//     tf::Executor executor;
//     tf::Taskflow flow;
//     auto [boil, grind, brew] = flow.emplace([] { ... }, [] { ... }, [] { ... });
//     brew.succeed(boil, grind);          // brew runs after both
//     boil.precede(brew);                 // the same, seen from the other side
//     executor.run(flow).get();           // waits, and passes on exceptions
//
// Here is a nightly report:
//
//     load_users  --+             +--> statistics --+
//                   +--> merge ---+                 +--> publish
//     load_orders --+             +--> charts     --+
//
// YOUR TASK: the function below runs the steps one after the other. Turn it into
// a graph: steps start as soon as they can, independent ones at the same time.
// If a step throws, the caller gets the exception, and nothing is published.
//
// Check it:  ./cppling check taskflow_report
// Stuck?     ./cppling hint taskflow_report
#pragma once

#include <functional>
#include <taskflow/taskflow.hpp>

struct Steps {
    std::function<void()> load_users;
    std::function<void()> load_orders;
    std::function<void()> merge;
    std::function<void()> statistics;
    std::function<void()> charts;
    std::function<void()> publish;
};

inline void run_report(tf::Executor& executor, const Steps& steps) {
    (void)executor;
    steps.load_users();
    steps.load_orders();
    steps.merge();
    steps.statistics();
    steps.charts();
    steps.publish();
}
