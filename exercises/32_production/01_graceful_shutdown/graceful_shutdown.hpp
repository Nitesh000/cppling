// graceful_shutdown: Leaving without breaking things
//
// Your server is stopped all the time: at every deployment, when a machine is
// replaced, when there are fewer users at night. The system sends SIGTERM, waits
// a while (30 seconds in Kubernetes), and then kills the process. If the program
// just disappears, customers see errors for work that was already accepted.
//
// A GRACEFUL SHUTDOWN has a fixed order:
//     1. accept nothing new            submit() returns false
//     2. finish what was accepted      the workers empty the queue
//     3. clean up                      join threads, close files, the logger last
//
// If that takes too long, there is plan B: throw away what hasn't started yet,
// and say how much it was, so that somebody can repeat it.
//
// Remember how a worker sleeps until there is something to do:
//
//     std::unique_lock lock(m);
//     cv.wait(lock, [&] { return door_open || !letters.empty(); });
//
// YOUR TASK: complete the class. It runs jobs on `workers` threads.
//   submit(job)  false after a shutdown has begun, and then the job never runs
//   drain()      stops accepting, runs everything that was accepted, and returns
//                when all of it is done
//   abort()      stops accepting, drops the jobs that haven't started, waits for
//                the running ones, and returns the number of dropped jobs
//   destructor   the same as drain()
//   Both may be called several times, also from two threads at once, and each
//   call returns only when all jobs are done. abort() while another thread is
//   draining must shorten that drain. Jobs don't throw, and they never call drain
//   or abort. They may call submit.
//
// Check it:  ./cppling check graceful_shutdown
// Stuck?     ./cppling hint graceful_shutdown

#pragma once

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

class JobServer {
public:
    explicit JobServer(int workers) {
        // TODO
        (void)workers;
    }
    ~JobServer() { drain(); }
    JobServer(const JobServer&) = delete;
    JobServer& operator=(const JobServer&) = delete;

    bool submit(std::function<void()> job) {
        // TODO: this runs the job in the thread of the caller, who has to wait
        job();
        return true;
    }

    void drain() {
        // TODO
    }

    std::size_t abort() {
        // TODO
        return 0;
    }

private:
    // TODO
};
