// job_system: solution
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
        const auto b = bottom_.load();
        if (b - top_.load() >= static_cast<std::int64_t>(slots_.size())) return false;
        slot(b).store(item);
        bottom_.store(b + 1);  // only now can a thief see the item
        return true;
    }

    // Only the owner. The newest item, or nullptr.
    T* pop() {
        // First announce that we take the last item, then look what the
        // thieves have done. The other way round, a thief could take the same
        // item between our look and our announcement.
        const auto b = bottom_.load() - 1;
        bottom_.store(b);
        auto t = top_.load();
        if (t > b) {
            bottom_.store(b + 1);  // it was empty, take the announcement back
            return nullptr;
        }
        T* item = slot(b).load();
        if (t == b) {
            // The last item. Whoever moves top_ forward gets it.
            if (!top_.compare_exchange_strong(t, t + 1)) item = nullptr;
            bottom_.store(b + 1);
        }
        return item;
    }

    // Anybody. The oldest item, or nullptr if there is none or somebody was faster.
    T* steal() {
        auto t = top_.load();
        if (t >= bottom_.load()) return nullptr;
        // Read first, claim second. After the claim, the owner may already
        // have put something new into this slot. If the claim fails, the
        // value may be wrong, but then nobody uses it.
        T* item = slot(t).load();
        return top_.compare_exchange_strong(t, t + 1) ? item : nullptr;
    }

private:
    std::vector<std::atomic<T*>> slots_;
    // On separate cache lines: thieves write one, the owner writes the other.
    alignas(64) std::atomic<std::int64_t> top_ = 0;     // the oldest item
    alignas(64) std::atomic<std::int64_t> bottom_ = 0;  // one behind the newest item
    // This is the Chase-Lev deque. All operations here use the default memory
    // order, sequential consistency, and pop needs it: its store to bottom_ and
    // its load of top_ must not change places. The published version saves
    // some of the cost with weaker orders and a fence. Get it right first.

    std::atomic<T*>& slot(std::int64_t index) { return slots_[static_cast<std::size_t>(index) & (slots_.size() - 1)]; }
};

class JobSystem {
    struct Job;

public:
    // Refers to a submitted job. May be copied, and may outlive the system.
    using Handle = std::shared_ptr<Job>;

    explicit JobSystem(unsigned workers) {
        for (unsigned i = 0; i < workers; ++i) queues_.push_back(std::make_unique<StealQueue<Job>>(1024));
        // Start only when all queues exist: workers look into all of them.
        for (unsigned i = 0; i < workers; ++i) threads_.emplace_back([this, i] { work(static_cast<int>(i)); });
    }

    ~JobSystem() {
        {
            std::unique_lock lock(mutex_);
            changed_.wait(lock, [this] { return unfinished_ == 0; });
            stopping_ = true;
        }
        changed_.notify_all();
        for (auto& t : threads_) t.join();
    }

    JobSystem(const JobSystem&) = delete;
    JobSystem& operator=(const JobSystem&) = delete;

    Handle submit(std::function<void()> work, const std::vector<Handle>& after = {}) {
        auto job = std::make_shared<Job>();
        job->work = std::move(work);
        {
            std::scoped_lock lock(mutex_);
            ++unfinished_;
        }
        // The extra 1 keeps the job from starting while we are still in this
        // loop and only some of the dependencies are registered.
        job->missing = static_cast<int>(after.size()) + 1;
        for (const auto& needed : after) {
            std::unique_lock lock(needed->mutex);
            if (!needed->done) {
                needed->followers.push_back(job);
                continue;
            }
            const auto error = needed->error;
            lock.unlock();
            dependency_done(job, error);
        }
        dependency_done(job, nullptr);
        return job;
    }

    void wait(const Handle& job) {
        while (!job->done) {
            const auto seen = events_.load();
            if (Job* other = find_job())
                run(other);
            else if (!job->done)
                sleep_until_change(seen);
        }
        std::scoped_lock lock(job->mutex);
        if (job->error) std::rethrow_exception(job->error);
    }

    template <class F>
    void parallel_for(std::size_t begin, std::size_t end, std::size_t grain, F f) {
        std::vector<Handle> jobs;
        for (std::size_t from = begin; from < end;) {
            const std::size_t to = from + std::min(grain, end - from);  // never past the end, and never overflows
            jobs.push_back(submit([&f, from, to] {
                for (std::size_t i = from; i < to; ++i) f(i);
            }));
            from = to;
        }
        // The jobs refer to f on our stack. So wait for every one of them,
        // even if the first has already failed.
        std::exception_ptr first;
        for (const auto& job : jobs) {
            try {
                wait(job);
            } catch (...) {
                if (!first) first = std::current_exception();
            }
        }
        if (first) std::rethrow_exception(first);
        // Splitting the range in halves, recursively, spreads the work faster
        // over many cores, because the thieves then help with submitting.
    }

private:
    struct Job {
        std::function<void()> work;
        std::atomic<int> missing = 0;       // dependencies that aren't done
        std::atomic<bool> done = false;
        std::mutex mutex;                   // protects what follows
        std::exception_ptr error;
        std::vector<Handle> followers;      // they wait for this job
        Handle self;                        // keeps a scheduled job alive, the queues hold bare pointers
    };

    std::vector<std::unique_ptr<StealQueue<Job>>> queues_;  // one per worker
    std::vector<std::thread> threads_;

    std::mutex mutex_;  // protects the three below, and sleeping
    std::deque<Job*> shared_;
    int unfinished_ = 0;
    bool stopping_ = false;
    std::condition_variable changed_;
    std::atomic<std::uint64_t> events_ = 0;  // grows when a job is scheduled or done

    // Which system does this thread work for, and with which number?
    static inline thread_local JobSystem* current_system = nullptr;
    static inline thread_local int current_worker = -1;

    void work(int number) {
        current_system = this;
        current_worker = number;
        while (true) {
            // Remember the counter BEFORE searching. If a job arrives while we
            // search, the counter has changed and we don't fall asleep.
            const auto seen = events_.load();
            if (Job* job = find_job())
                run(job);
            else if (!sleep_until_change(seen))
                return;
        }
    }

    // False if the system is being closed.
    bool sleep_until_change(std::uint64_t seen) {
        std::unique_lock lock(mutex_);
        changed_.wait(lock, [&] { return stopping_ || events_ != seen; });
        return !stopping_;
    }

    void announce() {
        {
            // Without the lock, the change could slip in between a sleeper's
            // last look at the counter and its falling asleep.
            std::scoped_lock lock(mutex_);
            ++events_;
        }
        // Waking everybody is simple but wasteful. Fast schedulers count the
        // sleepers and wake one per job, or nobody if nobody sleeps.
        changed_.notify_all();
    }

    Job* find_job() {
        const bool worker = current_system == this;
        if (worker)
            if (Job* job = queues_[static_cast<std::size_t>(current_worker)]->pop()) return job;
        {
            std::scoped_lock lock(mutex_);
            if (!shared_.empty()) {
                Job* job = shared_.front();
                shared_.pop_front();
                return job;
            }
        }
        // Begin at another victim each time, so thieves don't all rob the same one.
        static thread_local std::size_t start = static_cast<std::size_t>(current_worker + 1);
        ++start;
        for (std::size_t i = 0; i < queues_.size(); ++i)
            if (Job* job = queues_[(start + i) % queues_.size()]->steal()) return job;
        return nullptr;
    }

    void schedule(const Handle& job) {
        job->self = job;
        const bool queued = current_system == this && queues_[static_cast<std::size_t>(current_worker)]->push(job.get());
        if (!queued) {
            std::scoped_lock lock(mutex_);
            shared_.push_back(job.get());
        }
        announce();
    }

    void dependency_done(const Handle& job, const std::exception_ptr& error) {
        if (error) {
            std::scoped_lock lock(job->mutex);
            if (!job->error) job->error = error;
        }
        if (--job->missing == 0) schedule(job);
    }

    void run(Job* bare) {
        const Handle job = std::move(bare->self);  // from here on, this is the owner
        std::exception_ptr error;
        {
            std::scoped_lock lock(job->mutex);
            error = job->error;  // set if a dependency failed
        }
        if (!error) {
            try {
                job->work();
            } catch (...) {
                error = std::current_exception();
            }
        }
        job->work = nullptr;  // free what it captured, a handle may live long
        std::vector<Handle> followers;
        {
            std::scoped_lock lock(job->mutex);
            job->error = error;
            job->done = true;  // under the lock: submit adds a follower or sees this, never neither
            followers.swap(job->followers);
        }
        for (const auto& follower : followers) dependency_done(follower, error);
        {
            std::scoped_lock lock(mutex_);
            --unfinished_;
            ++events_;
            // Under the lock, because after it the destructor may finish and
            // take the condition variable with it.
            changed_.notify_all();
        }
    }
};
