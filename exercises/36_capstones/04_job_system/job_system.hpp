// job_system: Capstone: a work-stealing job system
//
// A game has 16 ms to compute a frame and wants to use all cores for it. A
// simple thread pool has one queue with one lock, and with many small jobs all
// threads stand in line at that lock. Modern schedulers (oneTBB, Taskflow, Go,
// Tokio) give every worker its OWN queue:
//
//     worker 0:  steal -> [ a | b | c | d ] <- push, pop      the owner works at
//     worker 1:  steal -> [ ] <- push, pop                    the "bottom", thieves
//                                                             take from the "top"
//
// A worker with nothing to do steals from a random other one. The owner takes
// the newest job, whose data is still in its cache. Thieves take the oldest,
// which is usually the largest piece of work. And they rarely meet.
//
// YOUR TASK, in stages. The check runs with the thread sanitizer.
//
//   1. StealQueue for one thread: push, pop (newest first), steal (oldest
//      first). A ring buffer whose indexes only grow. push returns false if it's full.
//   2. StealQueue with thieves: only the owner calls push and pop, anybody
//      calls steal, and every item is handed out exactly once. No mutex: use
//      the atomics that are there. The delicate case is the LAST item, which
//      owner and thief want at the same time. compare_exchange decides who gets it.
//   3. submit and wait. Submitted by a worker, a job goes to its own
//      queue; submitted from outside, or if that queue is full, to a shared
//      queue with a lock. The destructor finishes ALL jobs, also those that jobs
//      submit in the meantime. Workers without work must sleep, not spin.
//   4. Exceptions: a job may throw. wait throws it again, every time.
//   5. Dependencies: a job starts only after all jobs in `after` are done. If one
//      of them failed, it doesn't run and fails with the same exception.
//   6. Waiting inside a job. If every worker waits, nobody works. So a
//      thread in wait runs other jobs until the one it needs is done.
//   7. parallel_for: calls f(i) for each i from begin to end - 1, in jobs of at most
//      `grain` numbers. Returns when all are done, also if one of them threw. Then
//      it throws the exception.
//
// Check it:  ./cppling check job_system
// Stuck?     ./cppling hint job_system
#pragma once

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

// Holds pointers, but doesn't own what they point to.
template <class T>
class StealQueue {
public:
    // The capacity must be a power of two, so `index & (capacity - 1)` is the slot.
    explicit StealQueue(std::size_t capacity) : slots_(capacity) {}

    // Only the owner.
    bool push(T* item) {
        // TODO
        return false;
    }

    // Only the owner. The newest item, or nullptr.
    T* pop() {
        // TODO
        return nullptr;
    }

    // Anybody. The oldest item, or nullptr if there is none or somebody was faster.
    T* steal() {
        // TODO
        return nullptr;
    }

private:
    std::vector<std::atomic<T*>> slots_;
    // On separate cache lines: thieves write one, the owner writes the other.
    alignas(64) std::atomic<std::int64_t> top_ = 0;     // the oldest item
    alignas(64) std::atomic<std::int64_t> bottom_ = 0;  // one behind the newest item
};

class JobSystem {
    struct Job;

public:
    // Refers to a submitted job. May be copied, and may outlive the system.
    using Handle = std::shared_ptr<Job>;

    explicit JobSystem(unsigned workers) {
        // TODO
    }

    ~JobSystem() {
        // TODO
    }

    JobSystem(const JobSystem&) = delete;
    JobSystem& operator=(const JobSystem&) = delete;

    Handle submit(std::function<void()> work, const std::vector<Handle>& after = {}) {
        // TODO
        return nullptr;
    }

    void wait(const Handle& job) {
        // TODO
    }

    template <class F>
    void parallel_for(std::size_t begin, std::size_t end, std::size_t grain, F f) {
        // TODO
    }

private:
    struct Job {
        std::function<void()> work;
        // TODO
    };
};
