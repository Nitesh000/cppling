// one_place_mailbox: You've got mail
//
// Sometimes a thread has to wait until another one has done something. Asking again and again burns a whole
// processor core. A std::condition_variable lets the thread sleep until it is woken up:
//
//     std::unique_lock lock(mutex);
//     bell.wait(lock, [&] { return tea_is_ready; });      // sleeps until the condition is true
//     // here we hold the lock, and tea_is_ready is true
//
// and in the other thread:
//
//     { std::lock_guard lock(mutex); tea_is_ready = true; }
//     bell.notify_one();                                   // or notify_all()
//
// wait() unlocks the mutex while it sleeps, otherwise nobody could ever change the condition. Always pass the
// condition: threads sometimes wake up without a reason, and a notification sent before you wait is not stored.
//
// YOUR TASK: write a mailbox with room for exactly one letter. Several threads may put and take.
//   put       waits while the mailbox is full, then puts the letter in.
//   take      waits while it is empty, then takes the letter out.
//   take_for  like take, but gives up after the limit and returns nothing.
//
// Check it:  ./cppling check one_place_mailbox
// Stuck?     ./cppling hint one_place_mailbox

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
        // TODO
    }

    T take() {
        // TODO
        return T{};
    }

    std::optional<T> take_for(std::chrono::milliseconds limit) {
        // TODO
        return std::nullopt;
    }

private:
    std::mutex mutex_;
    std::optional<T> letter_;
};
