// deadline_budget: solution

#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <exception>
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

    // Many system calls read a negative timeout as "wait for ever". So never let
    // one get out of here.
    milliseconds remaining() const { return std::max(milliseconds(0), end_ - now_()); }
    bool expired() const { return remaining() == milliseconds(0); }

    // Can only shrink. That is the whole idea of passing a deadline on.
    Deadline at_most(milliseconds t) const { return Deadline(now_, std::min(t, remaining())); }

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
        Slot(Slot&& other) noexcept : bulkhead_(std::exchange(other.bulkhead_, nullptr)) {}
        // By value and swap: the old slot is given back when `other` dies.
        Slot& operator=(Slot other) noexcept {
            std::swap(bulkhead_, other.bulkhead_);
            return *this;
        }
        ~Slot() {
            if (bulkhead_) ++bulkhead_->free_;
        }

    private:
        Bulkhead* bulkhead_;
    };

    std::optional<Slot> enter() {
        // "Is it 0? Then take one" as two steps lets two threads take the last
        // slot. compare_exchange only writes if nobody was faster.
        // (std::counting_semaphore::try_acquire does the same job.)
        int n = free_.load();
        while (n > 0)
            if (free_.compare_exchange_weak(n, n - 1)) return Slot(this);
        return std::nullopt;
    }

    int free() const { return free_; }

private:
    std::atomic<int> free_;
};

// Calls a service. It throws if the deadline ends before the answer is there.
using Call = std::function<std::string(const std::string& service, const Deadline& deadline)>;

inline std::string load_ads(const Call& call, const Deadline& deadline, Bulkhead& slots) {
    using namespace std::chrono_literals;
    const std::string nothing = "no ads";
    const milliseconds spare = deadline.remaining() - 500ms;
    if (spare <= 0ms) return nothing;
    const auto slot = slots.enter();  // free again at the end of this function
    if (!slot) return nothing;
    try {
        return call("ads", deadline.at_most(std::min(spare, 200ms)));
    } catch (const std::exception&) {
        // Hiding an error is right here, and only here: a page without ads is
        // better than no page. A real system counts it in a metric.
        return nothing;
    }
}

inline std::string load_page(const Call& call, const Deadline& deadline, Bulkhead& ads_slots) {
    using namespace std::chrono_literals;
    auto important = [&](const std::string& service) {
        if (deadline.expired()) throw DeadlineExceeded();
        return call(service, deadline.at_most(2s));
    };
    const std::string user = important("user");
    const std::string ads = load_ads(call, deadline, ads_slots);
    const std::string stock = important("stock");
    return user + ", " + ads + ", " + stock;
}
