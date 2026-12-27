// thread_pool: solution

#pragma once

#include <condition_variable>
#include <deque>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

class ThreadPool {
public:
    // How many workers? For jobs that compute: std::thread::hardware_concurrency(). For jobs that mostly wait for a
    // network or a disk: more, but then coroutines (next chapter) are often the better tool.
    explicit ThreadPool(int workers) {
        workers_.reserve(workers);
        for (int i = 0; i < workers; ++i) workers_.emplace_back([this] { work(); });
    }

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    ~ThreadPool() {
        {
            std::lock_guard lock(mutex_);
            closing_ = true;
        }
        wake_.notify_all();
        // The jthreads join when workers_ is destroyed, which happens first, because it is the last member.
    }

    template <class F>
    auto submit(F job) -> std::future<std::invoke_result_t<F&>> {
        using Result = std::invoke_result_t<F&>;
        // A packaged_task can't be copied, but std::function needs copyable callables. A shared_ptr solves that. (With
        // std::move_only_function from C++23 you can move the task straight into the queue.)
        auto task = std::make_shared<std::packaged_task<Result()>>(std::move(job));
        auto result = task->get_future();
        {
            std::lock_guard lock(mutex_);
            jobs_.push_back([task] { (*task)(); });
        }
        wake_.notify_one();
        return result;
    }

private:
    void work() {
        while (true) {
            std::function<void()> job;
            {
                std::unique_lock lock(mutex_);
                wake_.wait(lock, [this] { return closing_ || !jobs_.empty(); });
                if (jobs_.empty()) return;  // closing, and nothing left to do
                job = std::move(jobs_.front());
                jobs_.pop_front();
            }
            job();  // never under the lock: the workers would take turns, and a job that calls submit() would hang
        }
    }

    std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<std::function<void()>> jobs_;
    bool closing_ = false;
    std::vector<std::jthread> workers_;  // last: starts after, and ends before, everything above

    // One lock for all is fine up to some 100 000 jobs per second. Beyond that, pools give each worker its own queue
    // and let idle workers steal from the others.
};
