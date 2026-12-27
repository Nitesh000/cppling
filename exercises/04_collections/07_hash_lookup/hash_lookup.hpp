// hash_lookup: Find it without searching
//
// Looking for one value in a vector means comparing it with every element. Do
// that for each of 10,000 elements, and you have up to 100,000,000 comparisons.
//
// A hash container computes from the value itself in which drawer it belongs, so
// it opens one drawer instead of all:
//
//     std::unordered_set<std::string> seen;
//     seen.insert("tea");               // values, each at most once
//     seen.contains("tea")              // true, with about one comparison
//
//     std::unordered_map<std::string, int> stock;
//     stock["tea"] = 4;                 // used like std::map
//
// The price: the elements have no useful order. When you need them sorted, use
// `std::set` and `std::map`.
//
// `insert` also reports whether the value was new:
//     seen.insert("tea").second         // false, it was already there
//
// YOUR TASK: both functions are correct, but they compare far too often. Make
// them fast with the containers above. The results must stay the same. `Isbn`
// (in isbn.hpp) is ready to be used in both containers.
//
// Check it:  ./cppling check hash_lookup
// Stuck?     ./cppling hint hash_lookup

#pragma once

#include <cstddef>
#include <vector>

#include "isbn.hpp"

// Returns the books without repetitions. The first of equal books stays, and the
// order doesn't change.
inline std::vector<Isbn> without_duplicates(const std::vector<Isbn>& books) {
    std::vector<Isbn> result;
    for (const Isbn& book : books) {
        bool found = false;
        for (const Isbn& other : result) {
            if (other == book) found = true;
        }
        if (!found) result.push_back(book);
    }
    return result;
}

// Returns, for every wanted book, its position on the shelf, or -1 when it isn't
// there. When a book is on the shelf several times, the first position counts.
inline std::vector<int> positions(const std::vector<Isbn>& shelf, const std::vector<Isbn>& wanted) {
    std::vector<int> result;
    for (const Isbn& book : wanted) {
        int position = -1;
        for (std::size_t i = 0; i < shelf.size(); ++i) {
            if (position == -1 && shelf[i] == book) position = static_cast<int>(i);
        }
        result.push_back(position);
    }
    return result;
}
