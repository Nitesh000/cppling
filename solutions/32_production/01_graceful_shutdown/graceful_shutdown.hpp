// graceful_shutdown: solution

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
    explicit JobServer(int workers) : running_(workers) {
        for (int i = 0; i < workers; ++i) threads_.emplace_back([this] { work(); });
    }
    ~JobServer() {
        drain();
        for (auto& t : threads_) t.join();
    }
    JobServer(const JobServer&) = delete;
    JobServer& operator=(const JobServer&) = delete;

    bool submit(std::function<void()> job) {
        {
            // The check and the push happen under one lock. Otherwise a shutdown
            // could slip in between, and an accepted job would never run.
            std::scoped_lock lock(m_);
            if (closed_) return false;
            jobs_.push_back(std::move(job));
        }
        changed_.notify_one();
        return true;
    }

    void drain() {
        std::unique_lock lock(m_);
        close_and_wait(lock);
    }

    std::size_t abort() {
        std::deque<std::function<void()>> dropped;  // destroyed after the lock is gone
        std::unique_lock lock(m_);
        dropped.swap(jobs_);
        close_and_wait(lock);
        return dropped.size();
    }

private:
    // Waiting for a counter instead of joining here: two threads may wait for
    // the same condition, but joining a thread twice is an error.
    void close_and_wait(std::unique_lock<std::mutex>& lock) {
        closed_ = true;
        changed_.notify_all();
        finished_.wait(lock, [this] { return running_ == 0; });
    }

    void work() {
        std::unique_lock lock(m_);
        for (;;) {
            changed_.wait(lock, [this] { return closed_ || !jobs_.empty(); });
            if (jobs_.empty()) break;  // closed, and nothing is left to do
            {
                auto job = std::move(jobs_.front());
                jobs_.pop_front();
                lock.unlock();
                job();
            }  // the job, and all it owns, is gone before we count as finished
            lock.lock();
        }
        if (--running_ == 0) finished_.notify_all();
    }

    std::mutex m_;
    std::condition_variable changed_, finished_;
    std::deque<std::function<void()>> jobs_;
    bool closed_ = false;
    int running_;
    std::vector<std::thread> threads_;  // last: the threads use everything above
};

// In main: block SIGTERM and SIGINT in all threads, let one thread wait with
// sigwait, and call drain() from there. A signal handler itself may do almost
// nothing: no locks, no memory, no logging. First tell the load balancer that you
// are going (readiness probe), and only then stop accepting.
