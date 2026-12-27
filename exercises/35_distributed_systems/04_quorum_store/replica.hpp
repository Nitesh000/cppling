// One computer that stores copies. You don't edit this file.
#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>

struct Versioned {
    std::uint64_t version = 0;         // 0: this replica never saw the key
    std::optional<std::string> value;  // empty: the key was deleted (a "tombstone")

    bool operator==(const Versioned&) const = default;
};

class Replica {
public:
    bool up = true;  // the tests switch replicas off and on. Switched off, a replica keeps its data

    // Both return "nothing" or false if the computer doesn't answer.
    std::optional<Versioned> read(const std::string& key) {
        if (!up) return std::nullopt;
        ++reads;
        auto it = data_.find(key);
        return it == data_.end() ? Versioned{} : it->second;
    }

    // Keeps whichever version is newer, so late and repeated writes are harmless.
    bool write(const std::string& key, const Versioned& entry) {
        if (!up) return false;
        ++writes;
        auto& mine = data_[key];
        if (entry.version > mine.version) mine = entry;
        return true;
    }

    int reads = 0;
    int writes = 0;

private:
    std::map<std::string, Versioned> data_;
};
