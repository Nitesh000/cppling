// projections: Sort by what?
//
// Often you don't want to compare whole objects, but one part of them. A
// projection is a function that is applied to each element before the algorithm
// looks at it. Pointers to members work too:
//
//     std::ranges::sort(cities, {}, &City::population);                 // small to big
//     std::ranges::sort(cities, std::ranges::greater{}, &City::population);  // big to small
//                               ^ how to compare        ^ what to compare
//
// `{}` stands for the default, std::ranges::less. Only the comparison sees the
// projected value; what gets moved around is still the whole City.
//
// `sort` may mix up elements that are equal. `stable_sort` keeps their order.
// To compare several things at once, project to a std::pair or std::tuple of them:
// tuples compare their first parts, and look at the next only if those are equal.
//
// YOUR TASK: write the functions for this music player.
//
// Check it:  ./cppling check projections
// Stuck?     ./cppling hint projections

#pragma once

#include <algorithm>
#include <functional>
#include <iterator>
#include <string>
#include <tuple>
#include <vector>

struct Song {
    std::string title;
    std::string artist;
    int seconds = 0;
    int plays = 0;
};

// Longest song first. Songs of equal length keep the order they had.
inline void longest_first(std::vector<Song>& songs) {
    // TODO
}

// By artist (A to Z). Songs of the same artist: most plays first. If that is
// equal too: by title (A to Z).
inline void by_artist_then_plays(std::vector<Song>& songs) {
    // TODO
}

// Just the titles, in the order of the songs. Look at std::ranges::transform
// and std::back_inserter.
inline std::vector<std::string> titles(const std::vector<Song>& songs) {
    return {};  // TODO
}

// `songs` is sorted by title already. Is there a song with this title? Use the
// order: std::ranges::binary_search needs about 20 comparisons for a million songs.
inline bool has_title(const std::vector<Song>& songs, const std::string& title) {
    return false;  // TODO
}
