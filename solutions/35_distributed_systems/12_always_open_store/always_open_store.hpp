// always_open_store: solution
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
    auto covers = [](const Clock& big, const Clock& small) {
        return std::ranges::all_of(small, [&](const auto& counter) {
            auto it = big.find(counter.first);
            return counter.second <= (it == big.end() ? 0 : it->second);
        });
    };
    return covers(y, x) && !covers(x, y);
}

inline void add_version(std::vector<Version>& siblings, const Version& version) {
    for (const auto& s : siblings)
        if (s.clock == version.clock || older(version.clock, s.clock)) return;
    std::erase_if(siblings, [&](const Version& s) { return older(s.clock, version.clock); });
    siblings.push_back(version);
    // This function is a merge in the sense of a CRDT: order and repetition
    // don't matter. That is why the rest of the store can be so careless
    // about lost, late and repeated messages.
}

class Node {
public:
    static constexpr sim::Time timeout = 200;

    using PutDone = std::function<void(bool ok)>;
    using GetDone = std::function<void(std::optional<std::vector<Version>> siblings)>;

    Node(int id, Config config, sim::Network<Message>& network) : id_(id), config_(config), network_(network) {}

    void put(const std::string& key, const std::string& value, const Clock& context, PutDone done) {
        Clock clock = context;
        // One counter for all keys: no number is ever used twice, so two
        // versions with the same clock are the same version.
        counter_ = std::max(counter_, clock[id_]) + 1;
        clock[id_] = counter_;
        const int request = ++last_request_;
        puts_[request] = {{}, std::move(done)};
        for (int replica : replicas_for(key, config_)) network_.send(id_, replica, ReplicaPut{request, key, {{clock, value}}});
        network_.after(timeout, [this, request] {
            if (auto pending = puts_.extract(request)) pending.mapped().done(false);
        });
        // Real systems wrap a pointer to the node here, or cancel the timer,
        // because the node could be gone by then. Here it outlives the network.
        //
        // A weakness: two clients that write through the same node with the
        // same old context get the clocks {1:5} and {1:6}. The second looks as
        // if it had seen the first, which is silently lost. "Dotted version
        // vectors" (used in Riak) fix that.
    }

    void get(const std::string& key, GetDone done) {
        const int request = ++last_request_;
        gets_[request] = {{}, {}, std::move(done)};
        for (int replica : replicas_for(key, config_)) network_.send(id_, replica, ReplicaGet{request, key});
        network_.after(timeout, [this, request] {
            if (auto pending = gets_.extract(request)) pending.mapped().done(std::nullopt);
        });
    }

    void sync() {
        if (config_.nodes < 2) return;
        const int other = static_cast<int>((id_ + network_.random().between(1, config_.nodes - 1)) % config_.nodes);
        Sync message;
        for (const auto& [key, siblings] : data_)
            if (std::ranges::contains(replicas_for(key, config_), other)) message.data[key] = siblings;
        // Sending everything is fine for a small store. Dynamo and Cassandra
        // compare hash trees (Merkle trees) first and send only the differences.
        if (!message.data.empty()) network_.send(id_, other, std::move(message));
    }

    void receive(int from, const Message& message) {
        std::visit([&](const auto& m) { handle(from, m); }, message);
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

    struct PendingPut {
        std::set<int> acks;  // node ids, because an ack can arrive twice
        PutDone done;
    };
    struct PendingGet {
        std::set<int> answers;
        std::vector<Version> siblings;
        GetDone done;
    };
    std::uint64_t counter_ = 0;
    int last_request_ = 0;
    std::map<int, PendingPut> puts_;
    std::map<int, PendingGet> gets_;

    void store(const std::string& key, const std::vector<Version>& versions) {
        for (const auto& version : versions) add_version(data_[key], version);
    }

    void handle(int from, const ReplicaPut& m) {
        store(m.key, m.versions);
        network_.send(id_, from, ReplicaPutAck{m.request});
    }
    void handle(int from, const ReplicaGet& m) { network_.send(id_, from, ReplicaGetReply{m.request, stored(m.key)}); }
    void handle(int, const Sync& m) {
        for (const auto& [key, versions] : m.data) store(key, versions);
    }

    void handle(int from, const ReplicaPutAck& m) {
        auto it = puts_.find(m.request);
        if (it == puts_.end()) return;  // already answered, or too late
        it->second.acks.insert(from);
        if (static_cast<int>(it->second.acks.size()) < config_.write_quorum) return;
        // Out of the map first: `done` may start the next request on this node.
        auto pending = puts_.extract(it);
        pending.mapped().done(true);
    }
    void handle(int from, const ReplicaGetReply& m) {
        auto it = gets_.find(m.request);
        if (it == gets_.end() || !it->second.answers.insert(from).second) return;
        for (const auto& version : m.versions) add_version(it->second.siblings, version);
        if (static_cast<int>(it->second.answers.size()) < config_.read_quorum) return;
        auto pending = gets_.extract(it);
        pending.mapped().done(std::move(pending.mapped().siblings));
    }
};
