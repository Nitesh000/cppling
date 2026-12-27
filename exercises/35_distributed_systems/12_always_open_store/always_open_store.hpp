// always_open_store: Checkpoint: the shop that never closes
//
// Raft refuses to work without a majority. An online shop would rather accept
// your order and sort out conflicts later. That is the idea of Amazon's
// Dynamo, and of Cassandra and Riak. In this project you build a small one. It
// uses most of what this chapter showed: versions with vector clocks, quorums,
// gossip-like repair and types that merge.
//
//     client --put--> node 4 (coordinator) --ReplicaPut--> nodes 1, 3, 5
//                             ^                              |
//                             +---- ReplicaPutAck -----------+
//                      W acks: the client hears "true"
//
// Every node accepts every request and passes it to the N nodes responsible
// for the key (replicas_for in cluster.hpp finds them). Two clients can
// change a key at the same time in different places. Then the store keeps
// BOTH values as SIBLINGS and shows them to the next reader, who merges them
// and writes the result back, together with the clocks it has seen.
//
// YOUR TASK, in this order. The tests are in the same order.
//
//   1. older: is clock x before clock y? (Missing counters are 0.)
//      add_version: put a version into a list of siblings. Leave it out if the
//      list has the same clock or a newer one; remove all that are older than it.
//   2. Node::receive for replicas: ReplicaPut stores all its versions and
//      sends an ack. ReplicaGet answers with the versions of the key, maybe none.
//   3. put: the clock of the new version is the context (what the client saw)
//      with the counter of THIS node set to one more than the largest it has
//      ever used or sees in the context. Send it to all replicas. Call done(true)
//      after W acks from different nodes, or done(false) after `timeout` ms.
//      get: ask all replicas, merge the first R answers with add_version, and
//      call done(siblings), or done(nullopt) after the timeout. An unknown key
//      gives an empty list. `done` is called exactly once per request.
//   4. sync, called every 200 ms: send one other random node, in one Sync
//      message, all versions of all keys for which that node is responsible
//      too. The receiver adds them. No message if there's nothing to send.
//
// If this node is a replica itself, send the message to yourself as well. The
// network delivers it, and you need no special case.
//
// Check it:  ./cppling check always_open_store
// Stuck?     ./cppling hint always_open_store
#pragma once

#include <algorithm>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "cluster.hpp"
#include "sim.hpp"

// True if y knows everything that x knows, and more.
inline bool older(const Clock& x, const Clock& y) {
    // TODO
    return false;
}

inline void add_version(std::vector<Version>& siblings, const Version& version) {
    // TODO
}

class Node {
public:
    static constexpr sim::Time timeout = 200;

    using PutDone = std::function<void(bool ok)>;
    using GetDone = std::function<void(std::optional<std::vector<Version>> siblings)>;

    Node(int id, Config config, sim::Network<Message>& network) : id_(id), config_(config), network_(network) {}

    void put(const std::string& key, const std::string& value, const Clock& context, PutDone done) {
        // TODO
    }

    void get(const std::string& key, GetDone done) {
        // TODO
    }

    void sync() {
        // TODO
    }

    void receive(int from, const Message& message) {
        // TODO
    }

    // For the tests: what this node has stored for a key.
    std::vector<Version> stored(const std::string& key) const {
        auto it = data_.find(key);
        return it == data_.end() ? std::vector<Version>{} : it->second;
    }

private:
    int id_;
    Config config_;
    sim::Network<Message>& network_;
    std::map<std::string, std::vector<Version>> data_;
};
