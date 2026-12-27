// closable_queue: solution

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
        {
            std::unique_lock lock(mutex_);
            // "closed" is part of the condition: a closed queue is a reason to stop waiting.
            not_full_.wait(lock, [this] { return closed_ || items_.size() < capacity_; });
            if (closed_) return false;
            items_.push_back(std::move(value));
        }
        not_empty_.notify_one();  // one new item is work for one consumer
        return true;
    }

    // There is deliberately no empty() or front(). The answer would be out of date before the caller could use it.
    // Interfaces for threads offer whole operations: "take one, or tell me that there is none".
    std::optional<T> pop() {
        std::optional<T> value;
        {
            std::unique_lock lock(mutex_);
            not_empty_.wait(lock, [this] { return closed_ || !items_.empty(); });
            if (items_.empty()) return std::nullopt;  // so it is closed. Items that are left come first
            value = std::move(items_.front());
            items_.pop_front();
        }
        not_full_.notify_one();
        return value;
    }

    void close() {
        {
            std::lock_guard lock(mutex_);
            closed_ = true;
        }
        // The news concerns everybody, so notify_all. With notify_one a single consumer would go home, and the
        // others would sleep for ever.
        not_empty_.notify_all();
        not_full_.notify_all();
    }

private:
    std::size_t capacity_;
    std::mutex mutex_;
    std::condition_variable not_empty_;
    std::condition_variable not_full_;
    std::deque<T> items_;
    bool closed_ = false;
};
