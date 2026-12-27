// taskflow_report: solution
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
    tf::Taskflow flow("nightly report");
    // The names appear in `flow.dump(std::cout)`, which prints the graph for
    // Graphviz, and in the profiler. Very useful when a graph has 200 steps.
    auto users = flow.emplace([&] { steps.load_users(); }).name("load_users");
    auto orders = flow.emplace([&] { steps.load_orders(); }).name("load_orders");
    auto merge = flow.emplace([&] { steps.merge(); }).name("merge");
    auto statistics = flow.emplace([&] { steps.statistics(); }).name("statistics");
    auto charts = flow.emplace([&] { steps.charts(); }).name("charts");
    auto publish = flow.emplace([&] { steps.publish(); }).name("publish");

    merge.succeed(users, orders);
    merge.precede(statistics, charts);
    publish.succeed(statistics, charts);

    // Nobody promises which thread runs what, or that two steps really overlap.
    // The arrows are the only guarantee. They also make the memory safe: what
    // merge wrote is visible to statistics, without a mutex.
    //
    // get() instead of wait(): only get() throws the exception of a step. The
    // steps behind it are skipped then. And we must wait here, because the
    // graph and the captured references live in this function.
    executor.run(flow).get();
}
