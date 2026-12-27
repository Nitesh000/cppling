// projections: solution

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

inline void longest_first(std::vector<Song>& songs) {
    // "Keep the order they had" is the definition of stable. Plain sort often
    // looks stable with a few elements and then surprises you with many.
    // Sorting upwards and reversing would be wrong: it turns equal songs around.
    std::ranges::stable_sort(songs, std::ranges::greater{}, &Song::seconds);
}

inline void by_artist_then_plays(std::vector<Song>& songs) {
    // A tuple is the shortest correct way to compare several members. The minus
    // turns the direction of one of them. (Careful with that trick: it fails for
    // unsigned numbers and for INT_MIN. The safe way is a comparison that puts
    // b.plays on the left side and a.plays on the right side.)
    std::ranges::sort(songs, {}, [](const Song& s) {
        // tuple of const references: comparing strings doesn't copy them.
        return std::tuple<const std::string&, int, const std::string&>(s.artist, -s.plays, s.title);
    });
}

inline std::vector<std::string> titles(const std::vector<Song>& songs) {
    std::vector<std::string> out;
    // We know the size, so one allocation is enough. back_inserter turns
    // "write here" into push_back. Writing to out.begin() would be a crash:
    // there are no elements yet.
    out.reserve(songs.size());
    std::ranges::transform(songs, std::back_inserter(out), &Song::title);
    return out;
}

inline bool has_title(const std::vector<Song>& songs, const std::string& title) {
    // Search with the same projection the data was sorted with. If you need the
    // song and not only yes or no, use std::ranges::lower_bound.
    return std::ranges::binary_search(songs, title, {}, &Song::title);
}
