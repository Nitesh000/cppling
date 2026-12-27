// consistent_hashing: Adding a server without moving everything
//
// A cache is spread over several servers. Which one has the key "user:42"? The
// obvious answer is hash(key) % number_of_servers. It works, until you add a
// server: then nearly every key gets another number, so nearly every key is on
// the wrong server, and the database behind the cache is hit by everything at
// once. This has taken down real websites.
//
// CONSISTENT HASHING fixes it. Think of all hash values as a ring:
//
//              0
//         C  /   \  A         Every server has a place on the ring: the
//           |     | <- key    hash of its name. A key belongs to the first
//         B  \   /            server you meet going clockwise (here B,
//              -              and after the largest value you go on at 0).
//
// A new server takes over only the keys between it and the one before it.
// All others stay where they are. One place per server divides the ring very
// unevenly, so each server gets many places ("virtual nodes"), for example
// at the hashes of "A#0", "A#1", "A#2" and so on.
//
// Cassandra, DynamoDB, Discord and many load balancers work like this.
//
// YOUR TASK: the class below gives correct answers, but it moves far too many
// keys. Change it to consistent hashing. Keep the public functions, and use
// the given hash64. The order in which servers were added must not matter,
// because every client computes the ring on its own.
//
// Check it:  ./cppling check consistent_hashing
// Stuck?     ./cppling hint consistent_hashing
#pragma once

#include <algorithm>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

// The same on every computer and in every run, unlike std::hash.
inline std::uint64_t hash64(std::string_view text) {
    std::uint64_t h = 0xcbf29ce484222325ULL;
    for (unsigned char c : text) h = (h ^ c) * 0x100000001b3ULL;
    h = (h ^ (h >> 32)) * 0xd6e8feb86659fd93ULL;  // mix, so similar texts end up far apart
    h = (h ^ (h >> 32)) * 0xd6e8feb86659fd93ULL;
    return h ^ (h >> 32);
}

class ServerMap {
public:
    // Adding a server twice changes nothing.
    void add(const std::string& server) {
        if (std::ranges::find(servers_, server) == servers_.end()) servers_.push_back(server);
        std::ranges::sort(servers_);
    }

    // Removing an unknown server changes nothing.
    void remove(const std::string& server) {
        std::erase(servers_, server);
    }

    // The server for a key, or "" if there are no servers.
    std::string owner(std::string_view key) const {
        if (servers_.empty()) return "";
        return servers_[hash64(key) % servers_.size()];
    }

private:
    std::vector<std::string> servers_;
};
