// moodycamel_log: solution
#pragma once

#include <blockingconcurrentqueue.h>

#include <array>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

class AsyncLog {
public:
    using Write = std::function<void(const std::vector<std::string>&)>;

    explicit AsyncLog(Write write) : write_(std::move(write)), writer_([this] { run(); }) {}

    ~AsyncLog() {
        // An empty optional wakes the writer and tells it to finish. A stop flag
        // alone would not wake it up. writer_ joins by itself after this.
        queue_.enqueue(std::nullopt);
    }

    AsyncLog(const AsyncLog&) = delete;
    AsyncLog& operator=(const AsyncLog&) = delete;

    // An allocation now and then, a few atomic operations, and no waiting.
    // The queue has no limit: if the disk is slower than the threads for a long
    // time, memory fills up. Real loggers drop lines or wait at some point.
    void log(std::string line) { queue_.enqueue(std::move(line)); }

private:
    void run() {
        std::array<std::optional<std::string>, 256> items;
        std::vector<std::string> lines;
        bool stopping = false;
        while (true) {
            // Asleep while the queue is empty. After the stop signal we must not
            // sleep any more, only take what is left.
            const std::size_t n = stopping ? queue_.try_dequeue_bulk(items.data(), items.size())
                                           : queue_.wait_dequeue_bulk(items.data(), items.size());
            if (stopping && n == 0) return;
            lines.clear();
            for (std::size_t i = 0; i < n; ++i) {
                // The signal is no proof that all lines are out: it comes from
                // another thread, so it may overtake them. Hence the last round.
                if (items[i]) lines.push_back(std::move(*items[i]));
                else stopping = true;
            }
            if (!lines.empty()) write_(lines);
        }
    }

    Write write_;
    moodycamel::BlockingConcurrentQueue<std::optional<std::string>> queue_;
    // The last member: it starts when the others exist, and ends before they
    // are destroyed.
    std::jthread writer_;
};
