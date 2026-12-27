// gossip_members: Rumours that find broken computers
//
// A cluster has 1000 computers. Each wants to know which others are alive. If
// everybody asks everybody, that's a million messages per round. A central
// list is one more thing that can break. GOSSIP is the third way: every
// second, tell what you know to a few random others. As with rumours, news
// reaches everybody after about log(n) rounds, and no single loss matters.
//
//     round 1:  A tells B           2 know
//     round 2:  A->C, B->D          4 know
//     round 3:  ...                 8 know
//
// What is told? For every member a HEARTBEAT: a counter that only the member
// itself increases. If you see a counter grow, directly or through others,
// that member is alive. If it hasn't grown for a while, it's suspicious.
// Don't send times: every computer has its own clock.
//
// After a restart the counter begins at 0 again, and nobody would believe it.
// So each start has a GENERATION number (often the time of the start). A
// larger generation always wins, whatever the counters say. `Beat` below
// compares in this way.
//
// Cassandra, Consul and Redis Cluster find dead members like this.
//
// YOUR TASK: finish Member. All of them run on the simulated network in
// sim.hpp, which loses messages and can be cut in two.
//
//   * join: remember a computer you may gossip with, although nothing is
//     known about it yet. It isn't alive before you have heard its beat.
//   * tick, called every 100 ms: increase your own heartbeat, then send
//     everything you know to `fanout` different random members (never to
//     yourself; to all of them if there are fewer). Also choose members that
//     seem dead. Otherwise a network that was cut in two never grows together.
//   * receive: for each entry keep the newer beat. Note the time on YOUR
//     clock when an entry becomes newer, and only then.
//   * alive: yourself, and everyone whose beat became newer at most
//     `suspect_after` ms ago.
//
// Check it:  ./cppling check gossip_members
// Stuck?     ./cppling hint gossip_members
#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <utility>
#include <vector>

#include "sim.hpp"

struct Beat {
    std::int64_t generation = -1;  // -1: never heard anything
    std::uint64_t counter = 0;

    auto operator<=>(const Beat&) const = default;  // generation first, then counter
};

using Rumours = std::map<int, Beat>;  // member -> its newest known beat

struct GossipConfig {
    std::size_t fanout = 2;
    sim::Time suspect_after = 2000;
};

class Member {
public:
    Member(int id, std::int64_t generation, GossipConfig config, sim::Network<Rumours>& network)
        : id_(id), config_(config), network_(network) {
        // TODO: what do you know about yourself?
    }

    void join(int other) {
        // TODO
    }

    void tick() {
        // TODO: network_.random() gives you random numbers, network_.send() sends
    }

    void receive(const Rumours& rumours) {
        // TODO
    }

    std::set<int> alive() const {
        // TODO
        return {};
    }

private:
    int id_;
    GossipConfig config_;
    sim::Network<Rumours>& network_;
};
