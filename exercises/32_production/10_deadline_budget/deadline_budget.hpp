// deadline_budget: Nobody is waiting any more
//
// A page needs three services, one after the other. Each call has a timeout of 2
// seconds, which sounds reasonable. But the user closes the page after 3 seconds,
// and in the worst case your server works for 6. The last calls do work for nobody.
//
//   TIMEOUT    "at most 2 seconds for this call"         starts again at each call
//   DEADLINE   "the whole request ends at 12:00:03"      is passed on, only shrinks
//
//     deadline 3.0 s   |-- user 1.2 --|---- stock 1.5 ----|- 0.3 left -|
//                                                          the third call gets 0.3
//
// gRPC sends the deadline along with every call, Go has it in its context.
//
// A second protection is the BULKHEAD, named after the walls inside of a ship: at
// most N calls to one service at the same time. If the slow one is full, new calls
// fail at once, and the rest of the ship stays dry.
//
// YOUR TASK: the code compiles, but the budget has holes. Repair it.
//   Deadline
//     - remaining() is never negative
//     - at_most(t) gives a deadline that ends t from now, but never later than
//       the deadline it was made from
//   Bulkhead
//     - enter() gives a Slot, or std::nullopt if all are taken. The slot becomes
//       free when the Slot is destroyed, exactly once, also after moves
//   load_page
//     - each call gets the time that remains, but at most 2 seconds
//     - without any time left, don't call: throw DeadlineExceeded
//     - "ads" are optional. If they fail in any way, or their bulkhead is full, the
//       page has "no ads". They get at most 200 ms, and 500 ms must stay
//       reserved for "stock" after them: without enough time for that, skip them
//     - errors of user and stock go on to the caller
//
// Check it:  ./cppling check deadline_budget
// Stuck?     ./cppling hint deadline_budget

#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

using std::chrono::milliseconds;
using Now = std::function<milliseconds()>;

struct DeadlineExceeded : std::runtime_error {
    DeadlineExceeded() : std::runtime_error("deadline exceeded") {}
};

class Deadline {
public:
    Deadline(Now now, milliseconds budget) : now_(std::move(now)), end_(now_() + budget) {}

    milliseconds remaining() const { return end_ - now_(); }
    bool expired() const { return now_() > end_; }

    Deadline at_most(milliseconds t) const { return Deadline(now_, t); }

private:
    Now now_;
    milliseconds end_;
};

class Bulkhead {
public:
    explicit Bulkhead(int slots) : free_(slots) {}

    class Slot {
    public:
        explicit Slot(Bulkhead* b) : bulkhead_(b) {}
        Slot(Slot&& other) = default;
        Slot& operator=(Slot&& other) = default;
        ~Slot() { ++bulkhead_->free_; }

    private:
        Bulkhead* bulkhead_;
    };

    std::optional<Slot> enter() {
        if (free_ == 0) return std::nullopt;
        --free_;
        return Slot(this);
    }

    int free() const { return free_; }

private:
    std::atomic<int> free_;
};

// Calls a service. It throws if the deadline ends before the answer is there.
using Call = std::function<std::string(const std::string& service, const Deadline& deadline)>;

inline std::string load_page(const Call& call, const Deadline& deadline, Bulkhead& ads_slots) {
    using namespace std::chrono_literals;
    const std::string user = call("user", deadline.at_most(2s));
    auto slot = ads_slots.enter();
    const std::string ads = call("ads", deadline.at_most(2s));
    const std::string stock = call("stock", deadline.at_most(2s));
    return user + ", " + ads + ", " + stock;
}
