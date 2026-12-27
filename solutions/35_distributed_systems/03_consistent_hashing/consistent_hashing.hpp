// consistent_hashing: solution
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
        for (int i = 0; i < places; ++i) ring_[hash64(server + "#" + std::to_string(i))] = server;
    }

    // Removing an unknown server changes nothing.
    void remove(const std::string& server) {
        std::erase_if(ring_, [&](const auto& place) { return place.second == server; });
    }

    // The server for a key, or "" if there are no servers.
    std::string owner(std::string_view key) const {
        if (ring_.empty()) return "";
        auto it = ring_.lower_bound(hash64(key));
        if (it == ring_.end()) it = ring_.begin();  // past the largest place: go on at 0
        return it->second;
    }

private:
    // The more places, the more even the load, and the larger the map. With n
    // places the load of a server varies by about 1/sqrt(n): 7 % for 200.
    static constexpr int places = 200;

    // An ordered map makes "the next place clockwise" a binary search. A
    // sorted std::vector would be faster to search, because it is one block of
    // memory. That is worth it when the ring changes once a day and is asked a
    // million times a second.
    //
    // Two places with the same 64-bit hash are so unlikely that production
    // code usually ignores them as well.
    std::map<std::uint64_t, std::string> ring_;
};
