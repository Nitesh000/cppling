// gossip_members: solution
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
        known_[id_] = {{generation, 0}, network_.now()};
    }

    void join(int other) {
        known_.try_emplace(other);  // keeps what is already known
    }

    void tick() {
        auto& self = known_[id_];
        ++self.beat.counter;
        self.renewed = network_.now();

        Rumours rumours;
        std::vector<int> others;
        for (const auto& [member, entry] : known_) {
            if (entry.beat.generation >= 0) rumours[member] = entry.beat;
            if (member != id_) others.push_back(member);
        }
        // The first steps of a Fisher-Yates shuffle: pick one of the rest,
        // swap it to the front, go on behind it. Nobody is picked twice.
        for (std::size_t i = 0; i < config_.fanout && i < others.size(); ++i) {
            const auto pick = network_.random().between(static_cast<std::int64_t>(i), static_cast<std::int64_t>(others.size()) - 1);
            std::swap(others[i], others[static_cast<std::size_t>(pick)]);
            network_.send(id_, others[i], rumours);
        }
    }

    void receive(const Rumours& rumours) {
        for (const auto& [member, beat] : rumours) {
            // Our own old beats come back to us from others. They are never
            // newer than what we have, so they need no special case.
            auto& mine = known_[member];
            if (beat > mine.beat) mine = {beat, network_.now()};
        }
    }

    std::set<int> alive() const {
        std::set<int> out{id_};
        for (const auto& [member, entry] : known_)
            if (entry.beat.generation >= 0 && network_.now() - entry.renewed <= config_.suspect_after) out.insert(member);
        return out;
        // "Alive" is an opinion, not a fact: a slow computer looks the same as
        // a dead one. A short limit finds crashes quickly but accuses healthy
        // members. Real systems (SWIM, Phi accrual) first ask others for a
        // second opinion, or compute a level of suspicion.
    }

private:
    int id_;
    GossipConfig config_;
    sim::Network<Rumours>& network_;

    struct Entry {
        Beat beat;
        sim::Time renewed = 0;  // on our own clock
    };
    // Dead members are never deleted here. Doing that too early is a classic
    // bug: a late rumour with an old beat would look like a new member.
    std::map<int, Entry> known_;
};
