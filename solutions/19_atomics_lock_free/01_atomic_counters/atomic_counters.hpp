// atomic_counters: solution

#pragma once

#include <atomic>

class RequestStats {
public:
    int next_ticket() {
        // One operation, one value. `++tickets_; return tickets_;` would be two, and two threads could get the same number.
        return tickets_.fetch_add(1) + 1;
    }

    void begin(long bytes) {
        open_.fetch_add(1);
        // For a pure statistic nobody cares in which order other threads see the changes, so the cheapest memory order is
        // enough. The next exercises explain that. When in doubt, leave the argument out: the default is the safest.
        bytes_.fetch_add(bytes, std::memory_order_relaxed);
    }

    bool finish() {
        // Exactly one caller changes the value from 1 to 0. std::shared_ptr finds its last owner in the same way.
        return open_.fetch_sub(1) == 1;
    }

    // The answers may be out of date as soon as you have them. And open() and bytes() together are not one consistent
    // picture. If you need that, use a mutex.
    int open() const { return open_.load(); }
    long bytes() const { return bytes_.load(std::memory_order_relaxed); }

private:
    std::atomic<int> tickets_ = 0;
    std::atomic<int> open_ = 0;
    std::atomic<long> bytes_ = 0;
};
