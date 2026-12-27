// checkpoint_crawler: solution

#pragma once

#include <condition_variable>
#include <deque>
#include <exception>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <stop_token>
#include <string>
#include <thread>
#include <utility>
#include <vector>

struct CrawlResult {
    std::set<std::string> pages;
    std::map<std::string, std::string> errors;
};

using Fetch = std::function<std::vector<std::string>(const std::string& url)>;

namespace crawler {

// All shared state in one class with one mutex. That is easier to get right than a mutex per container.
class Crawl {
public:
    Crawl(const std::string& start, const Fetch& fetch, std::stop_token stop)
        : fetch_(fetch), stop_(std::move(stop)), to_read_{start}, seen_{start} {}

    void work() {
        std::unique_lock lock(mutex_);
        while (true) {
            // Three reasons to wake up: there is work, everything is finished, or (inside wait) a stop request.
            changed_.wait(lock, stop_, [this] { return !to_read_.empty() || reading_ == 0; });
            if (stop_.stop_requested() || to_read_.empty()) return;

            std::string url = std::move(to_read_.front());
            to_read_.pop_front();
            ++reading_;

            // The slow part runs without the lock. Results go into local variables first.
            lock.unlock();
            std::vector<std::string> links;
            std::string error;
            bool ok = true;
            try {
                links = fetch_(url);
            } catch (const std::exception& e) {
                ok = false;
                error = e.what();
            }
            lock.lock();

            --reading_;
            if (ok)
                result_.pages.insert(url);
            else
                result_.errors.emplace(url, error);
            // Mark a page as seen when it goes INTO the list. Marking it after reading would be too late: others
            // could have added it again meanwhile.
            for (auto& link : links)
                if (seen_.insert(link).second) to_read_.push_back(link);

            // Several new links are work for several workers, and "finished" is news for all of them.
            changed_.notify_all();
        }
    }

    CrawlResult take_result() { return std::move(result_); }

private:
    const Fetch& fetch_;
    std::stop_token stop_;
    std::mutex mutex_;
    std::condition_variable_any changed_;
    std::deque<std::string> to_read_;
    std::set<std::string> seen_;
    int reading_ = 0;  // how many workers are inside fetch_
    CrawlResult result_;
};

}  // namespace crawler

inline CrawlResult crawl(const std::string& start, const Fetch& fetch, int workers, std::stop_token stop = {}) {
    crawler::Crawl state(start, fetch, std::move(stop));
    {
        std::vector<std::jthread> threads;
        threads.reserve(workers);
        for (int i = 0; i < workers; ++i) threads.emplace_back([&state] { state.work(); });
    }
    return state.take_result();  // all threads have joined, so no lock is needed
}

// Where to go from here: a limit per server (be polite), a maximum depth, retries with growing pauses, and a queue on
// disk, so that a crash doesn't lose three days of work. The structure stays the same.
