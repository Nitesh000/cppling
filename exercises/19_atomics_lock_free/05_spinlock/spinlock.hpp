// spinlock: Are we there yet?
//
// A std::mutex puts a waiting thread to sleep. That costs some microseconds. If a lock is held for a few nanoseconds only,
// it can be cheaper to stay awake and ask again and again: a spinlock. You need a single atomic flag:
//
//     std::atomic_flag door;                              // starts "clear"
//     bool was_set = door.test_and_set(order);            // sets it, and tells how it was before
//     bool is_set  = door.test(order);                    // only looks
//     door.clear(order);
//
// Two threads call test_and_set on a clear flag: exactly one gets `false`. That one has the lock.
//
// Now the memory orders. All that happens between lock() and unlock() must stay between them, and the next owner must see
// all of it. Unlocking hands something over, locking receives it. Which orders fit?
//
// While you wait, only look, with test(). Each test_and_set is a write, and forces the processor cores to pass the memory
// back and forth. And call std::this_thread::yield() now and then: on a full machine, the owner of the lock may be waiting
// for the very processor that you are keeping busy.
//
// YOUR TASK: write the lock, with the weakest correct memory orders. The function names are the ones that std::lock_guard
// and std::scoped_lock expect.
//
// Check it:  ./cppling check spinlock
// Stuck?     ./cppling hint spinlock

#pragma once

#include <atomic>
#include <thread>

class SpinLock {
public:
    void lock() {
        // TODO
    }

    // Doesn't wait. Returns whether we have the lock now.
    bool try_lock() {
        return false;  // TODO
    }

    void unlock() {
        // TODO
    }

private:
    std::atomic_flag locked_;
};
