// Types and helpers for the store. You don't edit this file.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

using Clock = std::map<int, std::uint64_t>;  // node id -> counter

struct Version {
    Clock clock;
    std::string value;
    bool operator==(const Version&) const = default;
};

struct Config {
    int nodes = 5;         // their ids are 0 to nodes - 1
    int copies = 3;        // N
    int write_quorum = 2;  // W
    int read_quorum = 2;   // R
};

struct ReplicaPut {
    int request;
    std::string key;
    std::vector<Version> versions;
};
struct ReplicaPutAck {
    int request;
};
struct ReplicaGet {
    int request;
    std::string key;
};
struct ReplicaGetReply {
    int request;  // the number from the ReplicaGet
    std::vector<Version> versions;
};
struct Sync {
    std::map<std::string, std::vector<Version>> data;
};
using Message = std::variant<ReplicaPut, ReplicaPutAck, ReplicaGet, ReplicaGetReply, Sync>;

// Which nodes have copies of a key? This is "rendezvous hashing", a relative
// of the hash ring: every node gets a score for this key, and the highest
// scores win. If a node goes away, only its own keys move.
inline std::vector<int> replicas_for(std::string_view key, const Config& config) {
    std::vector<std::pair<std::uint64_t, int>> scores;
    for (int node = 0; node < config.nodes; ++node) {
        std::uint64_t h = 0xcbf29ce484222325ULL + static_cast<std::uint64_t>(node) * 0x9e3779b97f4a7c15ULL;
        for (unsigned char c : key) h = (h ^ c) * 0x100000001b3ULL;
        h = (h ^ (h >> 32)) * 0xd6e8feb86659fd93ULL;
        scores.emplace_back(h ^ (h >> 32), node);
    }
    std::ranges::sort(scores, [](const auto& a, const auto& b) { return a > b; });
    std::vector<int> out;
    for (int i = 0; i < std::min(config.copies, config.nodes); ++i) out.push_back(scores[static_cast<std::size_t>(i)].second);
    return out;
}
