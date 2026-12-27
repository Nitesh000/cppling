// raft_log: One history for everybody
//
// A leader is elected. Now it has work to do: clients send it commands ("set x
// to 5"), and all computers must run the same commands in the same order.
// Then they all end in the same state. So the task is to copy a LOG:
//
//     index:       1       2       3       4
//     leader     [1:x=1] [1:y=2] [3:x=5] [3:y=0]     [term:command]
//     follower   [1:x=1] [1:y=2] [2:z=9]             <- wrong end, from an
//                                                       old leader of term 2
//
// The leader sends each follower the entries it misses, together with index and
// term of the entry just BEFORE them (prev). The follower accepts only if it
// has exactly that entry. If not, the leader steps back one entry and tries
// again, until both logs agree. From there on, the follower takes the
// leader's entries and throws away its own that contradict them.
//
// An entry that a majority has is COMMITTED: it can never be lost, and may be
// carried out. One famous trap: a leader may count copies only for entries of
// its OWN term. An older entry can sit on a majority and still be replaced
// later (figure 8 of the Raft paper). It becomes committed together with the
// first entry of the leader's own term that follows it.
//
// YOUR TASK: write Follower::receive and the functions of Leader. Indexes
// start at 1; 0 means "before the first entry", which has term 0.
//
//   Follower::receive, in this order:
//     * A request with an older term: refuse, and change nothing.
//     * Take over a newer term.
//     * No entry at prev_index with prev_term: refuse.
//     * Go through the new entries. Same index and same term: keep it. Another
//       term: delete it and all after it, then append. A late copy of an old
//       request must NOT shorten the log.
//     * The commit index grows to the leader's, but at most to the last entry
//       that this request has confirmed. It never shrinks.
//     * Reply ok with match = index of that last confirmed entry.
//   Leader
//     * propose appends a command and returns its index.
//     * request_for(f) has all entries from next_index of f on. At the
//       start, next_index is one after the leader's last entry.
//     * receive: with a higher term, stepped_down() is true from then on and
//       nothing else counts. Refused: next_index one back, but never below 1
//       nor to an entry that this follower already confirmed. Ok: remember the
//       match (it never shrinks) and look whether more is committed.
//
// Check it:  ./cppling check raft_log
// Stuck?     ./cppling hint raft_log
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
        // TODO
        return {term_, false, 0};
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
        // TODO
        return 0;
    }

    AppendRequest request_for(std::size_t follower) const {
        // TODO
        return {term_, 0, 0, {}, commit_};
    }

    void receive(std::size_t follower, const AppendReply& reply) {
        // TODO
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
};
