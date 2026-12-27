// raft_log: solution
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

using Term = std::uint64_t;

struct Entry {
    Term term;
    std::string command;
    bool operator==(const Entry&) const = default;
};

struct AppendRequest {
    Term term;                   // of the leader
    std::size_t prev_index;      // the entry before the new ones...
    Term prev_term;              // ...and its term
    std::vector<Entry> entries;  // may be empty: then it's just a heartbeat
    std::size_t commit;          // the leader's commit index
};

struct AppendReply {
    Term term;          // of the follower
    bool ok;
    std::size_t match;  // if ok: up to here the logs are equal
};

class Follower {
public:
    explicit Follower(Term term = 0, std::vector<Entry> log = {}) : term_(term), log_(std::move(log)) {}

    AppendReply receive(const AppendRequest& request) {
        if (request.term < term_) return {term_, false, 0};
        term_ = request.term;
        if (request.prev_index > log_.size()) return {term_, false, 0};  // a gap
        if (request.prev_index > 0 && log_[request.prev_index - 1].term != request.prev_term) return {term_, false, 0};

        // Entries with the same index and term are the same entry, because a
        // term has one leader and a leader never changes what it wrote. So
        // comparing terms is enough. Cutting the log without looking would be
        // simpler, and wrong: a late copy of an old request would delete
        // entries that this follower has already confirmed.
        std::size_t index = request.prev_index;
        for (const auto& entry : request.entries) {
            ++index;
            if (index <= log_.size()) {
                if (log_[index - 1].term == entry.term) continue;
                log_.resize(index - 1, Entry{});
            }
            log_.push_back(entry);
        }
        // Entries after `index` are unconfirmed, they may come from an old
        // leader. That's why the minimum is not taken with log_.size().
        commit_ = std::max(commit_, std::min(request.commit, index));
        return {term_, true, index};
    }

    Term term() const { return term_; }
    const std::vector<Entry>& log() const { return log_; }
    std::size_t commit_index() const { return commit_; }

private:
    Term term_;
    std::vector<Entry> log_;
    std::size_t commit_ = 0;
};

class Leader {
public:
    // `followers` is the number of the others: 4 in a cluster of 5.
    Leader(Term term, std::vector<Entry> log, std::size_t followers, std::size_t commit = 0)
        : term_(term), log_(std::move(log)), commit_(commit), next_(followers, log_.size() + 1), match_(followers, 0) {}

    std::size_t propose(std::string command) {
        log_.push_back({term_, std::move(command)});
        advance_commit();  // matters only for a cluster of one
        return log_.size();
    }

    AppendRequest request_for(std::size_t follower) const {
        const std::size_t prev = next_[follower] - 1;
        // Real implementations send at most a few hundred entries at once.
        return {term_, prev, prev == 0 ? 0 : log_[prev - 1].term,
                std::vector<Entry>(log_.begin() + static_cast<std::ptrdiff_t>(prev), log_.end()), commit_};
    }

    void receive(std::size_t follower, const AppendReply& reply) {
        if (reply.term > term_) stepped_down_ = true;
        if (stepped_down_ || reply.term < term_) return;  // too new, or an old copy
        if (!reply.ok) {
            // One step at a time is easy to get right, but slow for a follower
            // that is far behind. etcd lets the follower send a hint about
            // where to go on, which skips whole terms.
            next_[follower] = std::max(next_[follower] - 1, match_[follower] + 1);
            return;
        }
        match_[follower] = std::max(match_[follower], reply.match);  // replies can overtake each other
        next_[follower] = match_[follower] + 1;
        advance_commit();
    }

    bool stepped_down() const { return stepped_down_; }
    const std::vector<Entry>& log() const { return log_; }
    std::size_t commit_index() const { return commit_; }

private:
    Term term_;
    std::vector<Entry> log_;
    std::size_t commit_;
    std::vector<std::size_t> next_;   // per follower: the first entry to send
    std::vector<std::size_t> match_;  // per follower: the last entry it surely has
    bool stepped_down_ = false;

    void advance_commit() {
        // Sort what everybody has, the leader included, in descending order.
        // The value in the middle is what a majority has at least:
        //     5 5 3 2 0   ->  three of five have entry 3
        auto have = match_;
        have.push_back(log_.size());
        std::ranges::sort(have, std::greater{});
        const std::size_t index = have[have.size() / 2];
        if (index > commit_ && log_[index - 1].term == term_) commit_ = index;
    }
};
