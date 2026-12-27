// lost_votes: solution

#pragma once

#include <map>
#include <mutex>
#include <set>
#include <string>

class BallotBox {
public:
    void vote(const std::string& candidate) {
        // The lock needs a NAME. Without one it is a temporary object: locked and unlocked again before the next
        // line. clang-tidy finds this one (bugprone-unused-raii).
        std::lock_guard lock(mutex_);
        ++votes_[candidate];
    }

    // Every voter has one vote. Returns false, and counts nothing, when this voter was here before.
    bool vote_once(int voter, const std::string& candidate) {
        // Checking and inserting must happen under ONE lock. Before, two threads could both see "not voted yet",
        // each with a perfectly correct lock. TSan can't find that kind of mistake: it is no data race, but a race
        // condition in the logic. insert() does both in one step and tells whether the voter was new.
        std::lock_guard lock(mutex_);
        if (!voters_.insert(voter).second) return false;
        ++votes_[candidate];  // not vote(candidate): it would lock the same mutex again and wait for itself
        return true;
    }

    bool has_voted(int voter) const {
        std::lock_guard lock(mutex_);
        return voters_.contains(voter);
    }

    int total() const {
        // Reading needs the lock as well, as soon as somebody else may be writing.
        std::lock_guard lock(mutex_);
        int sum = 0;
        for (const auto& [candidate, n] : votes_) sum += n;
        return sum;
    }

    // The votes per candidate at this moment.
    std::map<std::string, int> results() const {
        // A copy. A reference would let the caller walk through the map after the lock is gone.
        std::lock_guard lock(mutex_);
        return votes_;
    }

private:
    mutable std::mutex mutex_;  // mutable: const functions need to lock it too
    std::map<std::string, int> votes_;
    std::set<int> voters_;
};
