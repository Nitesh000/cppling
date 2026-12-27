// raft_election: Who is the boss?
//
// Many systems need exactly one leader: one database that accepts writes, one
// scheduler that starts jobs. If the leader dies, the others must agree on a
// new one, and there must never be two. RAFT is the most popular way to do
// that. etcd (and so every Kubernetes cluster), Consul and CockroachDB run it.
//
// Time is divided into TERMS, numbered 1, 2, 3... Each has at most one leader.
//
//                 no heartbeat           votes from a majority
//     FOLLOWER -----------------> CANDIDATE ------------------> LEADER
//        ^                        |  ^   | time is up: again        |
//        |                        |  +---+ with a new term          |
//        +------------------------+---------------------------------+
//                    sees a higher term, or a leader of this term
//
//   * A leader sends heartbeats. A follower that hears nothing for its ELECTION
//     TIMEOUT starts a new term, votes for itself and asks all others.
//   * Everybody has one vote per term: first come, first served. Two majorities
//     always share a member, so two candidates can't both win the same term.
//   * The timeouts are random. Otherwise all would become candidates at the same
//     moment, again and again, and split the votes.
//   * A higher term in ANY message, also in a reply: take over the term, forget
//     your vote, become a follower. Then look at the message itself.
//   * A message with a lower term is from the past. Answer it with your own term
//     (so that the sender learns of it), but never grant anything. Ignore old replies.
//   * Vote only for a candidate whose log is at least as new as yours. Then
//     the winner has everything that was ever confirmed. That matters in the next
//     exercise; here the log is just a LogPosition, and <= compares it correctly.
//   * Term and vote must be on disk before you send a message about them.
//
// YOUR TASK: finish Node. tick(now) runs every 10 ms. Choose a new timeout from
// [timeout_min, timeout_max] whenever you hear from the leader of this term,
// grant a vote or start an election. A new leader sends heartbeats at once, then
// every `heartbeat_interval` ms. A cluster of one elects itself.
//
// Check it:  ./cppling check raft_election
// Stuck?     ./cppling hint raft_election
#pragma once

#include <compare>
#include <cstdint>
#include <functional>
#include <optional>
#include <set>
#include <utility>
#include <variant>

#include "sim.hpp"

using Term = std::uint64_t;

struct LogPosition {
    Term term = 0;
    std::uint64_t index = 0;
    auto operator<=>(const LogPosition&) const = default;  // a later term wins, then the longer log
};

struct VoteRequest {
    Term term;
    LogPosition last_log;
};
struct VoteReply {
    Term term;
    bool granted;
};
struct Heartbeat {
    Term term;
};
struct HeartbeatReply {
    Term term;
};
using Message = std::variant<VoteRequest, VoteReply, Heartbeat, HeartbeatReply>;
using Send = std::function<void(int to, const Message&)>;

// Survives a crash. Changing it counts as written to disk.
struct Disk {
    Term term = 0;
    std::optional<int> voted_for;
    LogPosition last_log;
};

enum class Role { follower, candidate, leader };

class Node {
public:
    static constexpr sim::Time heartbeat_interval = 50;
    static constexpr sim::Time timeout_min = 150;
    static constexpr sim::Time timeout_max = 300;

    // The members of the cluster have the ids 0 to cluster_size - 1.
    Node(int id, int cluster_size, Disk& disk, Send send, sim::Random random, sim::Time now)
        : id_(id), cluster_size_(cluster_size), disk_(disk), send_(std::move(send)), random_(random) {
        // TODO
    }

    Role role() const { return role_; }
    Term term() const { return disk_.term; }
    // The leader of the current term, if this node has heard of one.
    std::optional<int> leader() const { return leader_; }

    void tick(sim::Time now) {
        // TODO
    }

    void receive(int from, const Message& message, sim::Time now) {
        // TODO: std::visit([](const auto& m) { return m.term; }, message) works for all four kinds
    }

private:
    int id_;
    int cluster_size_;
    Disk& disk_;
    Send send_;
    sim::Random random_;
    Role role_ = Role::follower;
    std::optional<int> leader_;
};
