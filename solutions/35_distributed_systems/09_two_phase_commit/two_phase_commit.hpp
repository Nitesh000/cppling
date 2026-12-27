// two_phase_commit: solution
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <variant>

#include "sim.hpp"

struct Prepare {
    int tx;
    std::int64_t amount;  // what the balance changes by, may be negative
};
struct Vote {
    int tx;
    bool yes;
};
struct Decision {
    int tx;
    bool commit;
};
struct Ack {
    int tx;
};
using Message = std::variant<Prepare, Vote, Decision, Ack>;
using Send = std::function<void(int to, const Message&)>;

struct BankDisk {
    std::int64_t balance = 0;
    std::map<int, std::int64_t> prepared;  // tx -> amount: we said yes and wait
    std::map<int, bool> decided;           // tx -> was it committed?
};

struct Transaction {
    std::map<int, std::int64_t> amounts;  // bank -> amount
    std::optional<bool> commit;           // empty: not decided yet
};
struct CoordinatorDisk {
    std::map<int, Transaction> transactions;
};

class Bank {
public:
    Bank(BankDisk& disk, Send send) : disk_(disk), send_(std::move(send)) {}

    void receive(int from, const Message& message) {
        // Vote and Ack are for the coordinator, a bank never gets them.
        if (const auto* prepare = std::get_if<Prepare>(&message)) on_prepare(from, *prepare);
        if (const auto* decision = std::get_if<Decision>(&message)) on_decision(from, *decision);
    }

private:
    BankDisk& disk_;
    Send send_;

    std::int64_t free_money() const {
        std::int64_t free = disk_.balance;
        for (const auto& [tx, amount] : disk_.prepared)
            if (amount < 0) free += amount;
        return free;
    }

    void on_prepare(int from, const Prepare& p) {
        // An abort can overtake its Prepare. Saying yes now would reserve
        // money for a transaction that nobody will ever talk about again.
        if (disk_.decided.contains(p.tx)) return;
        if (!disk_.prepared.contains(p.tx)) {
            if (p.amount < 0 && free_money() + p.amount < 0) return send_(from, Vote{p.tx, false});
            disk_.prepared[p.tx] = p.amount;  // before the answer: a yes is a promise
        }
        send_(from, Vote{p.tx, true});
    }

    void on_decision(int from, const Decision& d) {
        // On a real disk, these changes must be one atomic write.
        if (!disk_.decided.contains(d.tx)) {
            if (auto it = disk_.prepared.find(d.tx); it != disk_.prepared.end()) {
                if (d.commit) disk_.balance += it->second;
                disk_.prepared.erase(it);
            }
            disk_.decided[d.tx] = d.commit;
        }
        send_(from, Ack{d.tx});  // also for a copy: maybe the first Ack was lost
    }
};

class Coordinator {
public:
    static constexpr sim::Time vote_timeout = 500;

    Coordinator(CoordinatorDisk& disk, Send send) : disk_(disk), send_(std::move(send)) {
        // The votes were only in memory. Nobody can have been told "commit"
        // without it being on disk, so aborting is always safe here. The
        // first tick spreads the news.
        for (auto& [id, tx] : disk_.transactions)
            if (!tx.commit) tx.commit = false;
    }

    void begin(int id, std::map<int, std::int64_t> amounts, sim::Time now) {
        disk_.transactions[id] = Transaction{std::move(amounts), std::nullopt};
        deadline_[id] = now + vote_timeout;
        remind(id);
    }

    void receive(int from, const Message& message) {
        if (const auto* vote = std::get_if<Vote>(&message)) {
            auto& tx = disk_.transactions.at(vote->tx);
            if (tx.commit) return;  // too late to change anything
            if (!vote->yes) return decide(vote->tx, false);
            auto& yes = answered_[vote->tx];
            yes.insert(from);  // a set: two copies of one vote are one vote
            if (yes.size() == tx.amounts.size()) decide(vote->tx, true);
        } else if (const auto* ack = std::get_if<Ack>(&message)) {
            answered_[ack->tx].insert(from);
        }
    }

    void tick(sim::Time now) {
        for (const auto& [id, tx] : disk_.transactions) {
            if (!tx.commit && now >= deadline_[id])
                decide(id, false);
            else
                remind(id);
        }
        // A finished transaction stays in the map for ever here. A real
        // coordinator deletes it once everybody has sent an Ack.
    }

    // true: committed, false: aborted, nothing: not decided yet
    std::optional<bool> outcome(int id) const { return disk_.transactions.at(id).commit; }

private:
    CoordinatorDisk& disk_;
    Send send_;
    std::map<int, sim::Time> deadline_;
    std::map<int, std::set<int>> answered_;  // who voted yes or, after the decision, sent an Ack

    void decide(int id, bool commit) {
        // This one write is the moment in which the transaction happens.
        // Before it, a crash means abort. After it, nothing can stop it.
        disk_.transactions.at(id).commit = commit;
        answered_[id].clear();
        remind(id);
    }

    // Sends the current question or decision to everybody who hasn't answered it.
    void remind(int id) {
        const auto& tx = disk_.transactions.at(id);
        for (const auto& [bank, amount] : tx.amounts) {
            if (answered_[id].contains(bank)) continue;
            if (tx.commit)
                send_(bank, Decision{id, *tx.commit});
            else
                send_(bank, Prepare{id, amount});
        }
    }
};
