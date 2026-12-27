// raft_election: solution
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
        restart_timeout(now);
    }

    Role role() const { return role_; }
    Term term() const { return disk_.term; }
    // The leader of the current term, if this node has heard of one.
    std::optional<int> leader() const { return leader_; }

    void tick(sim::Time now) {
        if (role_ == Role::leader) {
            if (now >= next_heartbeat_) broadcast_heartbeat(now);
        } else if (now >= election_at_) {
            start_election(now);
        }
    }

    void receive(int from, const Message& message, sim::Time now) {
        // The rule about higher terms is the same for all messages, so it
        // stands here once. Forgetting it in one of the handlers is the most
        // common mistake in home-made Raft.
        const Term term = std::visit([](const auto& m) { return m.term; }, message);
        if (term > disk_.term) {
            disk_.term = term;
            disk_.voted_for.reset();
            role_ = Role::follower;
            leader_.reset();
        }
        std::visit([&](const auto& m) { handle(from, m, now); }, message);
    }

private:
    int id_;
    int cluster_size_;
    Disk& disk_;
    Send send_;
    sim::Random random_;
    Role role_ = Role::follower;
    std::optional<int> leader_;
    std::set<int> votes_;
    sim::Time election_at_ = 0;
    sim::Time next_heartbeat_ = 0;

    void restart_timeout(sim::Time now) { election_at_ = now + random_.between(timeout_min, timeout_max); }

    void broadcast(const Message& message) {
        for (int peer = 0; peer < cluster_size_; ++peer)
            if (peer != id_) send_(peer, message);
    }

    void broadcast_heartbeat(sim::Time now) {
        next_heartbeat_ = now + heartbeat_interval;
        broadcast(Heartbeat{disk_.term});
    }

    void start_election(sim::Time now) {
        ++disk_.term;
        disk_.voted_for = id_;
        role_ = Role::candidate;
        leader_.reset();
        votes_ = {id_};
        restart_timeout(now);  // a new random one, so a split vote rarely repeats
        broadcast(VoteRequest{disk_.term, disk_.last_log});
        win_if_majority(now);  // a cluster of one is done already
    }

    void win_if_majority(sim::Time now) {
        // More than half of ALL members, not of those that answer.
        if (static_cast<int>(votes_.size()) * 2 <= cluster_size_) return;
        role_ = Role::leader;
        leader_ = id_;
        broadcast_heartbeat(now);  // at once, before somebody else's patience ends
    }

    // From here on m.term <= disk_.term, because receive() has caught up.

    void handle(int from, const VoteRequest& m, sim::Time now) {
        const bool free = !disk_.voted_for || *disk_.voted_for == from;  // the same question twice gets the same answer
        const bool granted = m.term == disk_.term && free && disk_.last_log <= m.last_log;
        if (granted) {
            disk_.voted_for = from;  // before the reply: after a crash we must not vote again
            restart_timeout(now);
        }
        send_(from, VoteReply{disk_.term, granted});
    }

    void handle(int from, const VoteReply& m, sim::Time now) {
        // A vote for an earlier term, or one that comes after we have won or lost.
        if (m.term != disk_.term || role_ != Role::candidate || !m.granted) return;
        votes_.insert(from);  // a set, because the network may deliver a vote twice
        win_if_majority(now);
    }

    void handle(int from, const Heartbeat& m, sim::Time now) {
        if (m.term == disk_.term) {
            role_ = Role::follower;  // a candidate gives up: this term has a leader
            leader_ = from;
            restart_timeout(now);
        }
        send_(from, HeartbeatReply{disk_.term});
    }

    // The term in it was the message, and receive() has dealt with that.
    void handle(int, const HeartbeatReply&, sim::Time) {}
};
