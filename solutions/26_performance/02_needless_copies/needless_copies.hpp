// needless_copies: solution

#pragma once

#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "photo.hpp"

inline std::vector<Photo> load(const std::vector<std::string>& names) {
    std::vector<Photo> photos;
    photos.reserve(names.size());  // one allocation, and the elements never move
    int width = 100;
    for (const auto& name : names) {
        photos.emplace_back(name, width, 100);  // built in place
        width += 10;
    }
    // Don't write `return std::move(photos)`. The compiler builds the result directly in the caller's variable (NRVO),
    // and std::move would prevent exactly that.
    return photos;
}

inline long total_pixels(const std::vector<Photo>& photos) {
    long total = 0;
    for (const auto& photo : photos) total += photo.pixels();
    return total;
}

// Expects at least one photo. The result lives as long as the vector, so don't call this with a temporary one.
inline const Photo& largest(const std::vector<Photo>& photos) {
    // A pointer, because a reference can't be changed to refer to another photo.
    const Photo* best = &photos[0];
    for (const auto& photo : photos)
        if (photo.pixels() > best->pixels()) best = &photo;
    return *best;
}

// By value on purpose: this function needs photos of its own. The caller decides whether they are copied or moved in.
// This is called a sink parameter.
inline std::vector<Photo> only_wide(std::vector<Photo> photos) {
    std::erase_if(photos, [](const Photo& p) { return p.width <= p.height; });
    return photos;  // parameters are moved out automatically
}

inline void append(std::vector<Photo>& all, std::vector<Photo> more) {
    // insert knows how many are coming, so it allocates at most once. Calling reserve before every append would be a
    // mistake: it gives exactly what you ask for and so defeats the doubling, and many small appends become slow.
    all.insert(all.end(), std::make_move_iterator(more.begin()), std::make_move_iterator(more.end()));
}
