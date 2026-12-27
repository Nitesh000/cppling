// fencing_tokens: solution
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
        // Every lease gets a new number, no matter how the last one ended. A
        // lease that ran out is exactly the dangerous case: its owner may
        // still believe in it. A real service writes last_token_ to disk
        // before answering, so that a restart doesn't begin at 1 again.
        current_ = Lease{worker, ++last_token_, now + duration_};
        return current_;
    }

    // Extends a lease, so that it ends `duration` from now. Only possible while it is valid.
    bool renew(Lease& lease, Time now) {
        // The token identifies the lease. The worker's name doesn't: the same
        // worker may have lost this lease and got another one since.
        if (!current_ || current_->token != lease.token || now >= current_->ends) return false;
        current_->ends = now + duration_;
        lease.ends = current_->ends;
        return true;
    }

    // Gives the lock back early. Does nothing if this lease is no longer the current one.
    void release(const Lease& lease) {
        if (current_ && current_->token == lease.token) current_.reset();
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
        // The storage makes the final decision, not the worker and not the
        // clock. An equal token is fine: one lease, many writes.
        //
        // One lock protects all files here, so the largest token has to be
        // remembered for the whole storage, not per file. Otherwise a late
        // worker could still write to files the new owner hasn't touched yet.
        if (token < largest_token_) return false;
        largest_token_ = token;
        files_[file] = std::move(data);
        return true;
    }

    std::string read(const std::string& file) const {
        auto it = files_.find(file);
        return it == files_.end() ? "" : it->second;
    }

private:
    std::map<std::string, std::string> files_;
    std::uint64_t largest_token_ = 0;
};
