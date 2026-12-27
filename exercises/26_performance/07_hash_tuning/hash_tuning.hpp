// hash_tuning: Hash maps in the fast lane
//
// std::unordered_map finds a key in constant time, IF the hash function spreads the keys well. Keys with the same hash
// end up in the same bucket and must be compared one after the other. With a bad hash, the map is a slow linked list:
//
//     good:  [a] [b] [ ] [c] [d]           bad:  [ ] [ ] [a]->[b]->[c]->[d] [ ] [ ]
//
// Two more things cost time. A growing map REHASHES: it gets a bigger table and distributes everything again. If you
// know the number of keys, reserve(n) avoids that. And a map with std::string keys wants a std::string for each search.
// If you have a std::string_view, you would have to build a string, only to throw it away again.
//
// C++20 helps: if both the hash and the comparison contain a type named is_transparent, then find() accepts everything
// that they accept.
//
//     struct AnyCase {                          // the same idea for a std::set, which needs only a comparison
//         using is_transparent = void;
//         bool operator()(std::string_view a, std::string_view b) const;
//     };
//
// YOUR TASK:
//   1. CellHash: x ^ y gives 0 for every cell on the diagonal, and (1, 2) collides with (2, 1). Write a better hash. Cells
//      in a grid should get different hashes, and their lowest bits should be spread well, too.
//   2. WordCounter: reading a word that is already known must not use the heap, neither in add nor in count. The
//      constructor should prepare the table for `expected` different words. Each new word may cost two allocations: its
//      node and its long text.
//
// Check it:  ./cppling check hash_tuning
// Stuck?     ./cppling hint hash_tuning

#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>

struct Cell {
    int x = 0;
    int y = 0;
    bool operator==(const Cell&) const = default;
};

struct CellHash {
    std::size_t operator()(const Cell& c) const { return std::hash<int>{}(c.x) ^ std::hash<int>{}(c.y); }
};

class WordCounter {
public:
    explicit WordCounter(std::size_t expected) {
        static_cast<void>(expected);  // TODO
    }

    void add(std::string_view word) {
        const std::string key(word);
        if (counts_.count(key) == 0) counts_[key] = 0;
        counts_[key] += 1;
    }

    int count(std::string_view word) const {
        const auto it = counts_.find(std::string(word));
        return it == counts_.end() ? 0 : it->second;
    }

    std::size_t size() const { return counts_.size(); }

private:
    std::unordered_map<std::string, int> counts_;
};
