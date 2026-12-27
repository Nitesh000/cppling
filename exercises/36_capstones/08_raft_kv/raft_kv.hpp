// raft_kv: Capstone: a replicated key-value store
//
// This is where the whole course has been heading: the core of etcd, the
// database that every Kubernetes cluster trusts. Five computers hold the same data. Any
// two may crash, the network may lose, delay and repeat messages or fall apart,
// and still no confirmed write is lost and no client ever reads old data.
//
//     client -- request --> Server ---- propose ----> Raft <-- messages --> others
//                             ^                         |
//                             |                         | apply, in the same order
//                             +------ result ------ Store on every computer
//
//   Raft    keeps one log of commands on all computers. It doesn't know what they mean.
//   Store   a map. The same commands in the same order give the same map.
//   Server  connects both and answers the clients.
//
// You know elections and log replication from chapter 35. Here they come together,
// and three new ideas make the system usable. The types are in types.hpp.
//
// YOUR TASK, in stages:
//
//   1. Elections, as in the exercise raft_election: random timeouts, one vote per
//      term, vote only for a log at least as new as your own (compare the last
//      term, then the last index). Leaders send an AppendRequest at once and then every
//      heartbeat_interval ms, with whatever that follower misses.
//   2. Replication, as in raft_log. propose appends on the leader and sends at
//      once; others return nullopt. A new leader first appends an entry with an
//      EMPTY command: with it, all older entries can be committed too (remember
//      the rule about older terms). Call `apply` for every committed entry, in order,
//      once, but not for empty commands.
//   3. Crashes: a new Raft gets the old Disk. All that must survive is there
//      before a message about it goes out. Commands are applied again from the start.
//   4. Store: get, put, append and remove. A client that hears nothing asks again,
//      so a command may be in the log twice. Remember for each client the last
//      sequence number and its result. A repeated command changes nothing and
//      gives the remembered result.
//   5. Server: request answers not_leader at once if this isn't the leader.
//      Otherwise it answers when the command is applied. If another command appears at
//      that index, or this node stops being the leader, the answer is not_leader: the
//      client will try again elsewhere. Reads go through the log as well, or an old
//      leader that nobody listens to any more would answer with old data.
//   6. Snapshots: a log can't grow for ever. When Disk::log has more than
//      `snapshot_after` entries that are applied, the Server replaces them by a snapshot of the
//      Store. A follower that needs entries that are gone gets InstallSnapshot.
//      What does the Store have to remember besides the map?
//   7. Chaos. Everything breaks all the time, and clients check every answer.
//
// If a test with a seed fails, print what happens. The same seed gives the same run.
//
// Check it:  ./cppling check raft_kv
// Stuck?     ./cppling hint raft_kv
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "sim.hpp"
#include "types.hpp"

class Raft {
public:
    static constexpr sim::Time heartbeat_interval = 50;
    static constexpr sim::Time timeout_min = 150;
    static constexpr sim::Time timeout_max = 300;

    struct Callbacks {
        Send send;
        std::function<void(Index, const std::string& command)> apply;
        std::function<void(const std::string& data)> restore;  // replace the state by this snapshot
    };

    // The nodes have the ids 0 to cluster_size - 1.
    Raft(int id, int cluster_size, Disk& disk, Callbacks callbacks, sim::Random random, sim::Time now)
        : id_(id), cluster_size_(cluster_size), disk_(disk), callbacks_(std::move(callbacks)), random_(random) {
        // TODO
    }

    bool is_leader() const {
        // TODO
        return false;
    }
    Term term() const { return disk_.term; }
    // The leader of the current term, if known.
    std::optional<int> leader() const {
        // TODO
        return std::nullopt;
    }

    // Runs every 10 ms.
    void tick(sim::Time now) {
        // TODO
    }

    void receive(int from, const Message& message, sim::Time now) {
        // TODO
    }

    // Returns the index at which the command will be applied, if nothing goes wrong.
    std::optional<Index> propose(std::string command, sim::Time now) {
        // TODO
        return std::nullopt;
    }

    // `data` is the state after the entry `index`, which must be applied. The
    // log up to there isn't needed any more.
    void compact(Index index, std::string data) {
        // TODO
    }

private:
    int id_;
    int cluster_size_;
    Disk& disk_;
    Callbacks callbacks_;
    sim::Random random_;
};

// The state machine. It must be deterministic: no clock, no random numbers.
class Store {
public:
    // Returns the value for get ("" if the key is missing), and "" for all others.
    std::string apply(const Command& command) {
        // TODO
        return "";
    }

    std::string snapshot() const {
        // TODO: put_number and put_text in types.hpp help
        return "";
    }

    void restore(const std::string& snapshot) {
        // TODO
    }
};

class Server {
public:
    static constexpr std::size_t snapshot_after = 50;
    using Done = std::function<void(const Reply&)>;

    Server(int id, int cluster_size, Disk& disk, Send send, sim::Random random, sim::Time now)
        : disk_(disk),
          raft_(id, cluster_size, disk,
                {std::move(send), [this](Index index, const std::string& command) { apply(index, command); },
                 [this](const std::string& data) { store_.restore(data); }},
                random, now) {}

    void tick(sim::Time now) {
        // TODO: more than this
        raft_.tick(now);
    }

    void receive(int from, const Message& message, sim::Time now) {
        // TODO: more than this
        raft_.receive(from, message, now);
    }

    // `done` is called once, now or later. Never, if this node crashes before.
    void request(const Command& command, Done done, sim::Time now) {
        // TODO
    }

    const Raft& raft() const { return raft_; }
    const Store& store() const { return store_; }

private:
    Disk& disk_;
    Store store_;  // before raft_: its constructor may already restore a snapshot
    Raft raft_;

    void apply(Index index, const std::string& text) {
        // TODO
    }
};
