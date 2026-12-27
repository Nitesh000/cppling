// lost_votes: Bug hunt: lost votes
//
// When two threads touch the same data at the same time, and at least one of them writes, you have a data race.
// `++n` looks like one step, but it is three: read n, add one, write n. Two threads can both read 7 and both
// write 8, and a vote is lost. In C++ a data race is undefined behaviour: anything may happen, not only a wrong sum.
//
// The cure is a mutex ("mutual exclusion"). Only one thread can hold it, all others wait at the door:
//
//     std::mutex door;
//     {
//         std::lock_guard guard(door);   // locks. The destructor unlocks, also after an exception
//         kitchen.cook();
//     }
//
// ThreadSanitizer (TSan) is switched on for this exercise. It watches every memory access and reports two that
// can collide, with the line numbers of both. It stops at the first one, so expect a new report after each repair.
//
// YOUR TASK: a hall full of machines calls this class from many threads. Somebody has already added a mutex, but
// votes still get lost and some people vote twice. Find all the mistakes. You may change return types, but the
// tests keep calling the same functions.
//
// Check it:  ./cppling check lost_votes
// Stuck?     ./cppling hint lost_votes

#pragma once

#include <map>
#include <mutex>
#include <set>
#include <string>

class BallotBox {
public:
    void vote(const std::string& candidate) {
        std::lock_guard<std::mutex>{mutex_};
        ++votes_[candidate];
    }

    // Every voter has one vote. Returns false, and counts nothing, when this voter was here before.
    bool vote_once(int voter, const std::string& candidate) {
        if (has_voted(voter)) return false;
        {
            std::lock_guard lock(mutex_);
            voters_.insert(voter);
        }
        vote(candidate);
        return true;
    }

    bool has_voted(int voter) const {
        std::lock_guard lock(mutex_);
        return voters_.contains(voter);
    }

    int total() const {
        int sum = 0;
        for (const auto& [candidate, n] : votes_) sum += n;
        return sum;
    }

    // The votes per candidate at this moment.
    const std::map<std::string, int>& results() const {
        std::lock_guard lock(mutex_);
        return votes_;
    }

private:
    mutable std::mutex mutex_;  // mutable: const functions need to lock it too
    std::map<std::string, int> votes_;
    std::set<int> voters_;
};
