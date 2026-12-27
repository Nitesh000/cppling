// thread_pool: Hire them once
//
// Starting a thread costs time (tens of microseconds) and memory. For many small jobs you hire a few workers once,
// and give them a queue of jobs:
//
//     submit(job) --> [ job | job | job ] --> worker 1, worker 2, ... worker n
//          |                                         |
//          '--> std::future  <------ result ---------'
//
// Every web server, database and game engine has one of these inside.
//
// The queue holds jobs of one single type, std::function<void()>, but users submit functions with all kinds of
// results. std::packaged_task<R()> helps: it wraps a function, and calling it puts the result, or the exception,
// into a future.
//
//     std::packaged_task<int()> task([] { return 6 * 7; });
//     std::future<int> answer = task.get_future();
//     task();                           // answer.get() is now 42
//
// YOUR TASK: write the pool.
//   submit        queues the job and returns a future for its result, whatever the type. It may be called from
//                 several threads, and from inside a job.
//   ~ThreadPool   finishes all jobs that were submitted, then ends the workers.
//   A job that throws doesn't harm its worker. The exception is in the future.
//   Jobs start in the order in which they were submitted.
//
// Check it:  ./cppling check thread_pool
// Stuck?     ./cppling hint thread_pool

#pragma once

#include <condition_variable>
#include <deque>
#include <functional>
#include <future>
#include <mutex>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

class ThreadPool {
public:
    explicit ThreadPool(int workers) {
        // TODO
    }

    template <class F>
    auto submit(F job) -> std::future<std::invoke_result_t<F&>> {
        // TODO: this runs the job in the thread of the caller
        std::packaged_task<std::invoke_result_t<F&>()> task(std::move(job));
        task();
        return task.get_future();
    }

private:
    // TODO
};
