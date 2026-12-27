// closable_queue: The conveyor belt
//
// The most useful building block of concurrent programs is a queue between threads. Some threads produce work,
// others consume it, and none of them knows the others:
//
//     producer --\                        /--> consumer
//                 >--> [ job | job | job ] --> consumer
//     producer --/                        \--> consumer
//
// Two questions decide whether it survives in production:
//   What if the producers are faster?  Without a limit the queue eats all your memory. With one, push has to wait
//                                      ("back pressure"), and the producers slow down by themselves.
//   How does it end?                   Somebody closes the queue. Consumers still get what is left, and then learn
//                                      that nothing more will come.
//
// YOUR TASK: write the queue.
//   push   waits while the queue is full. Returns false, without storing anything, if the queue is closed, also
//          when that happens during the waiting.
//   pop    waits while the queue is empty. Returns nothing when it is closed AND empty.
//   close  wakes up everybody who waits. Closing twice is fine.
//
// Check it:  ./cppling check closable_queue
// Stuck?     ./cppling hint closable_queue

#pragma once

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <utility>

template <class T>
class ClosableQueue {
public:
    explicit ClosableQueue(std::size_t capacity) : capacity_(capacity) {}

    bool push(T value) {
        // TODO
        return false;
    }

    std::optional<T> pop() {
        // TODO
        return std::nullopt;
    }

    void close() {
        // TODO
    }

private:
    std::size_t capacity_;
    std::mutex mutex_;
    std::deque<T> items_;
    bool closed_ = false;
};
