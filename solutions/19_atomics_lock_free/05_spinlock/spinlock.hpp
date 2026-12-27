// spinlock: solution

#pragma once

#include <atomic>
#include <thread>

class SpinLock {
public:
    void lock() {
        while (true) {
            // Acquire: nothing from inside the protected part may move up, before the lock. It pairs with the release in
            // unlock(), so we see all that the previous owner wrote.
            if (!locked_.test_and_set(std::memory_order_acquire)) return;
            // Relaxed: this is just a peek. The decision is made by the test_and_set above.
            for (int i = 0; locked_.test(std::memory_order_relaxed); ++i)
                if (i % 64 == 63) std::this_thread::yield();
        }
    }

    // Doesn't wait. Returns whether we have the lock now.
    bool try_lock() { return !locked_.test_and_set(std::memory_order_acquire); }

    // Release: nothing from inside the protected part may move down, behind the unlocking.
    void unlock() { locked_.clear(std::memory_order_release); }

private:
    std::atomic_flag locked_;
};

// Should you use it? Rarely. If the system pauses the owner of the lock, all others burn their time for nothing. A modern
// std::mutex spins for a moment by itself before it goes to sleep, and an uncontended one costs only about 20 ns. Spinlocks have
// their place in kernels and in real-time audio or trading code, where each thread has a processor core of its own.
// C++20 offers a middle way: locked_.wait(true) sleeps until somebody calls locked_.notify_one().
