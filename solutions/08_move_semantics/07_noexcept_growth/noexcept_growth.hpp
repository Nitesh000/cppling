// noexcept_growth: solution

#pragma once

#include <cstddef>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "pixels.hpp"

// The word `noexcept` on both moves would have been enough. But all five
// functions only did what the compiler does anyway, so the rule of zero is even
// better: the generated moves are noexcept if those of all members are.
class Photo {
public:
    Photo(std::string title, std::size_t size) : title_(std::move(title)), pixels_(size) {}

    const std::string& title() const { return title_; }
    std::size_t size() const { return pixels_.size(); }

private:
    std::string title_;
    Pixels pixels_;
};

inline int closed_albums = 0;

class Album {
public:
    explicit Album(std::string name) : name_(std::move(name)) {}

    // This destructor switched the automatic moves off. We need it, so we ask
    // for the other four explicitly: "rule of five defaults". If you declare one
    // of the five, declare all, and readers see at once what the class can do.
    ~Album() { ++closed_albums; }
    Album(const Album&) = default;
    Album& operator=(const Album&) = default;
    Album(Album&&) noexcept = default;
    Album& operator=(Album&&) noexcept = default;

    void add(Photo photo) { photos_.push_back(std::move(photo)); }

    const std::string& name() const { return name_; }
    const std::vector<Photo>& photos() const { return photos_; }

private:
    std::string name_;
    std::vector<Photo> photos_;
};

// Professionals protect themselves against losing this by accident:
static_assert(std::is_nothrow_move_constructible_v<Photo>);
static_assert(std::is_nothrow_move_constructible_v<Album>);

// If you know the number of elements, photos.reserve(100) avoids the growing
// altogether. That is better still than cheap moves.
