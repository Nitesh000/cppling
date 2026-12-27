// one_place_mailbox: solution

#pragma once

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <utility>

template <class T>
class Mailbox {
public:
    void put(T letter) {
        {
            std::unique_lock lock(mutex_);
            emptied_.wait(lock, [this] { return !letter_; });
            letter_ = std::move(letter);
        }
        // Notify after unlocking: the woken thread needs the mutex at once. Notifying under the lock is correct too.
        filled_.notify_one();
    }

    T take() {
        std::unique_lock lock(mutex_);
        filled_.wait(lock, [this] { return letter_.has_value(); });
        return remove(lock);
    }

    std::optional<T> take_for(std::chrono::milliseconds limit) {
        std::unique_lock lock(mutex_);
        // wait_for returns the value of the condition: false means the time is over and there is still no letter.
        if (!filled_.wait_for(lock, limit, [this] { return letter_.has_value(); })) return std::nullopt;
        return remove(lock);
    }

private:
    T remove(std::unique_lock<std::mutex>& lock) {
        T letter = std::move(*letter_);
        letter_.reset();  // moving out of an optional doesn't make it empty
        lock.unlock();
        emptied_.notify_one();
        return letter;
    }

    std::mutex mutex_;
    // Two conditions, two condition variables. With a single one, notify_one could wake another taker instead of a
    // waiting putter. It would go back to sleep and everybody would wait for ever. The alternative is notify_all.
    std::condition_variable filled_;
    std::condition_variable emptied_;
    std::optional<T> letter_;
};
