// hash_lookup: solution

#pragma once

#include <cstddef>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "isbn.hpp"

inline std::vector<Isbn> without_duplicates(const std::vector<Isbn>& books) {
    std::vector<Isbn> result;
    // Two containers with different jobs: the set answers "seen before?", the
    // vector remembers the order. The set alone would lose the order.
    std::unordered_set<Isbn> seen;
    for (const Isbn& book : books) {
        // insert searches and adds in one step. contains() followed by insert()
        // is fine too, it just opens the drawer twice.
        if (seen.insert(book).second) result.push_back(book);
    }
    return result;
}

inline std::vector<int> positions(const std::vector<Isbn>& shelf, const std::vector<Isbn>& wanted) {
    // Walk along the shelf once and write down where everything is. This is
    // called an index, and databases do exactly the same.
    std::unordered_map<Isbn, int> index;
    for (std::size_t i = 0; i < shelf.size(); ++i) {
        // emplace adds the pair only when the key is new, so the first position
        // wins. `index[shelf[i]] = i` would let the last one win.
        index.emplace(shelf[i], static_cast<int>(i));
    }

    std::vector<int> result;
    for (const Isbn& book : wanted) {
        const auto it = index.find(book);
        result.push_back(it == index.end() ? -1 : it->second);
    }
    return result;
}

// For a handful of elements, the simple loop over a vector is often faster than
// a hash container, because the computer loves memory that lies in one piece.
// The gain appears when both lists can grow.
