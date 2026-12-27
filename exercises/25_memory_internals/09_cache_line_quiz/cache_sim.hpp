// A tiny model of the first-level data cache of a CPU. You don't need to change this file, but it is worth reading.
//
// Memory is divided into lines of 64 bytes. An address belongs to one set, and each set has room for 8 lines. When a
// ninth line is needed, the one that wasn't used for the longest time has to go ("least recently used").
// Real CPUs also guess which line comes next and load it early. This model doesn't.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

class CacheSim {
public:
    static constexpr std::size_t line_size = 64;
    static constexpr std::size_t ways = 8;
    static constexpr std::size_t sets = 64;  // 64 sets * 8 lines * 64 bytes = 32 KB

    // Reads one value of up to 8 bytes that doesn't cross a line.
    void read(std::uint64_t address) {
        const std::uint64_t line = address / line_size;
        auto& set = cache_[line % sets];
        auto it = std::ranges::find(set, line);
        if (it != set.end()) {
            set.erase(it);
        } else {
            ++misses_;
            if (set.size() == ways) set.erase(set.begin());
        }
        set.push_back(line);  // the most recently used line is at the end
    }

    // How many lines had to be fetched from the slow memory since the last call?
    int take_misses() {
        const int m = misses_;
        misses_ = 0;
        return m;
    }

private:
    std::vector<std::vector<std::uint64_t>> cache_{sets};
    int misses_ = 0;
};
