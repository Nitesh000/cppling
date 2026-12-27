// needless_copies: The copies nobody asked for
//
// In C++, copying is the default, and it is silent. `auto x = y;` copies, a parameter without & copies, a loop
// `for (auto x : list)` copies every element. For an int that's perfect. For a photo of 20 megabytes it isn't.
//
//     void print(Report r);          // copies the report for every call
//     void print(const Report& r);   // looks at the original
//
// A growing std::vector is another source: when it is full, it gets a bigger block and moves everything over. If you
// know the final size, tell it: `v.reserve(n)`. And `v.emplace_back(a, b)` builds the element in its final place.
//
// This is usually the cheapest speed-up in a C++ program, and the code gets no uglier.
//
// YOUR TASK: the functions below are correct, but they copy far too much. Type Photo counts its copies and moves.
// Bring them down, and keep the results the same. You may change parameter and return types, as long as the calls in the
// tests still compile. No function needs a single copy, if the caller doesn't need its photos any more:
//   - load:         no copies, and at most one move per photo
//   - total_pixels, largest: no copies, no moves
//   - only_wide:    called with std::move(photos), no copies
//   - append:       called with std::move(more), no copies
//
// Check it:  ./cppling check needless_copies
// Stuck?     ./cppling hint needless_copies

#pragma once

#include <string>
#include <utility>
#include <vector>

#include "photo.hpp"

inline std::vector<Photo> load(const std::vector<std::string>& names) {
    std::vector<Photo> photos;
    int width = 100;
    for (auto name : names) {
        Photo photo(name, width, 100);
        photos.push_back(photo);
        width += 10;
    }
    return photos;
}

inline long total_pixels(std::vector<Photo> photos) {
    long total = 0;
    for (auto photo : photos) total += photo.pixels();
    return total;
}

// Expects at least one photo.
inline Photo largest(std::vector<Photo> photos) {
    Photo best = photos[0];
    for (auto photo : photos)
        if (photo.pixels() > best.pixels()) best = photo;
    return best;
}

// Photos that are wider than high, in the same order.
inline std::vector<Photo> only_wide(std::vector<Photo> photos) {
    std::vector<Photo> result;
    for (auto photo : photos)
        if (photo.width > photo.height) result.push_back(photo);
    return result;
}

inline void append(std::vector<Photo>& all, std::vector<Photo> more) {
    for (auto photo : more) all.push_back(photo);
}
