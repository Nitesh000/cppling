// atomic_counters: Counting without a queue at the door
//
// A mutex around a single number is a lot of ceremony. A std::atomic<T> can be read and changed by many threads at the
// same time, with no lock at all. The processor has special instructions for it:
//
//     std::atomic<int> visitors = 0;
//     visitors.fetch_add(5);              // one indivisible step. Returns the value from BEFORE
//     int n = visitors.load();
//     ++visitors;                         // also one step. Returns the new value
//
// But only a single operation is indivisible. Between two operations, other threads can do anything:
//
//     ++visitors;
//     if (visitors == 100) give_a_prize();      // visitors may be 103 by now, and nobody gets the prize
//
// So the value that an operation RETURNS is precious. It is the only one that belongs to you alone.
//
// YOUR TASK: this class counts the requests of a server, in many threads. Make it correct without a mutex.
//   next_ticket   every call returns a different number: 1, 2, 3 ...
//   finish        returns true for exactly one caller: the one that ended the last open request.
//
// Check it:  ./cppling check atomic_counters
// Stuck?     ./cppling hint atomic_counters

#pragma once

class RequestStats {
public:
    int next_ticket() {
        ++tickets_;
        return tickets_;
    }

    void begin(long bytes) {
        ++open_;
        bytes_ += bytes;
    }

    bool finish() {
        --open_;
        return open_ == 0;
    }

    int open() const { return open_; }
    long bytes() const { return bytes_; }

private:
    int tickets_ = 0;
    int open_ = 0;
    long bytes_ = 0;
};
