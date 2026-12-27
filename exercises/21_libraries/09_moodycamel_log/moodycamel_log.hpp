// moodycamel_log: Don't wait for the disk
//
// Here every thread that logs a line waits until it is written, and all of them
// queue up behind one mutex. The usual cure: threads only put their line into a
// queue, and ONE thread in the background writes, many lines at a time.
//
//     thread 1 --+
//     thread 2 --+--> [ queue ] --> writer thread --> write({line, line, line})
//     thread 3 --+
//
// moodycamel::ConcurrentQueue is a famous lock-free queue for many threads. Its
// brother BlockingConcurrentQueue can also sleep until something arrives:
//
//     moodycamel::BlockingConcurrentQueue<int> q;
//     q.enqueue(5);
//     int one;
//     q.wait_dequeue(one);                              // sleeps while empty
//     std::array<int, 64> many;
//     std::size_t n = q.wait_dequeue_bulk(many.data(), many.size());  // 1 to 64
//     bool got = q.try_dequeue(one);                    // never sleeps
//
// Values from ONE thread stay in order. Between threads there is no promise!
//
// YOUR TASK: rebuild AsyncLog in this way.
// - log() never waits for write.
// - write is only called by one background thread, with 1 to 256 lines. Lines
//   that are waiting are written together.
// - The destructor writes everything that was logged before, then ends.
//   (Nobody calls log() any more at that time.) No busy waiting.
//
// Check it:  ./cppling check moodycamel_log
// Stuck?     ./cppling hint moodycamel_log
#pragma once

#include <blockingconcurrentqueue.h>

#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

class AsyncLog {
public:
    using Write = std::function<void(const std::vector<std::string>&)>;

    explicit AsyncLog(Write write) : write_(std::move(write)) {}

    void log(std::string line) {
        std::scoped_lock lock(m_);
        write_({std::move(line)});
    }

private:
    Write write_;
    std::mutex m_;
};
