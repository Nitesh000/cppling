// fencing_tokens: Bug hunt: the lock with two owners
//
// Several workers want to change the same file, one at a time. They ask a lock
// service. A worker can crash while it holds the lock, so the service only
// gives out a LEASE: a lock that ends by itself after some time.
//
// Leases have a famous problem. A worker can be paused (garbage collection, a
// virtual machine that moves) and not notice that its time is over:
//
//     worker 1:  gets lease ---- pause ------------------ writes!   <- too late
//     worker 2:                      gets lease -- writes
//
// Checking the clock before writing doesn't help, because the pause can come
// right after the check. The cure: every lease has a FENCING TOKEN, a number
// that is larger than all numbers given out before. Each write brings its
// token, and the storage refuses a token that is smaller than the largest one
// it has seen. In etcd and ZooKeeper such numbers are built in.
//
// These reports came in from production:
//
//   1. "Worker 1 woke up after a long pause and overwrote the newer data."
//   2. "Two workers got a lease with the same token."
//   3. "Worker 1 extended a lease that it had lost to worker 2 long ago."
//   4. "Worker 1 cleaned up after itself, and worker 2 lost its lock."
//
// YOUR TASK: find and fix the bugs behind the reports. Don't change the public
// functions. The time is a parameter, so you don't need a real clock.
//
// Check it:  ./cppling check fencing_tokens
// Stuck?     ./cppling hint fencing_tokens
#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>

using Time = std::int64_t;  // milliseconds

struct Lease {
    std::string owner;
    std::uint64_t token = 0;
    Time ends = 0;  // the lease is over from this moment on
};

class LockService {
public:
    explicit LockService(Time duration) : duration_(duration) {}

    // A new lease, or nothing if somebody (even the same worker) has one.
    std::optional<Lease> acquire(const std::string& worker, Time now) {
        if (current_ && now < current_->ends) return std::nullopt;
        const std::uint64_t token = current_ ? current_->token : ++last_token_;
        current_ = Lease{worker, token, now + duration_};
        return current_;
    }

    // Extends a lease, so that it ends `duration` from now. Only possible while it is valid.
    bool renew(Lease& lease, Time now) {
        if (!current_ || lease.ends < current_->ends - duration_) return false;
        current_->ends = now + duration_;
        lease.ends = current_->ends;
        return true;
    }

    // Gives the lock back early. Does nothing if this lease is no longer the current one.
    void release(const Lease& lease) {
        if (current_ && lease.token != 0) current_.reset();
    }

private:
    Time duration_;
    std::uint64_t last_token_ = 0;
    std::optional<Lease> current_;
};

class Storage {
public:
    // Returns false if the write is refused.
    bool write(const std::string& file, std::string data, std::uint64_t token) {
        auto& entry = files_[file];
        if (token < entry.token) return false;
        entry.data = std::move(data);
        return true;
    }

    std::string read(const std::string& file) const {
        auto it = files_.find(file);
        return it == files_.end() ? "" : it->second.data;
    }

private:
    struct Entry {
        std::string data;
        std::uint64_t token = 0;
    };
    std::map<std::string, Entry> files_;
};
