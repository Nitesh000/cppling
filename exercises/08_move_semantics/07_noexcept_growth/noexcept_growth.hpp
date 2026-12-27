// noexcept_growth: The vector that doesn't trust you
//
// When a std::vector is full, it gets a bigger block and brings its elements
// there. Moving them would be fast. But imagine a move throws in the middle:
//
//     old block:  [ gone ][ gone ][ C ][ D ]
//     new block:  [  A   ][  B   ][ ! ]          neither block is complete
//
// push_back promises that after an exception the vector is unchanged. So the
// vector moves only if your move constructor is marked `noexcept`, a promise
// that it never throws. Otherwise it plays safe and COPIES everything. Your
// program is right, but slow, and nobody tells you.
//
//     Egg(Egg&& other) noexcept;
//
// A second trap has the same effect. If you write a destructor, a copy
// constructor or a copy assignment (even with `= default`), the compiler no
// longer makes the move functions, and std::move quietly copies.
//
// YOUR TASK: Photo and Album are copied when vectors of them grow. Change them
// so that no Pixels are copied, only moved.
//   - Copying photos and albums must still be possible.
//   - Album still tells `closed_albums` when it is destroyed.
//   - Don't change pixels.hpp.
//
// Check it:  ./cppling check noexcept_growth
// Stuck?     ./cppling hint noexcept_growth

#pragma once

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "pixels.hpp"

class Photo {
public:
    Photo(std::string title, std::size_t size) : title_(std::move(title)), pixels_(size) {}

    Photo(const Photo& other) : title_(other.title_), pixels_(other.pixels_) {}
    Photo& operator=(const Photo& other) {
        title_ = other.title_;
        pixels_ = other.pixels_;
        return *this;
    }

    Photo(Photo&& other) : title_(std::move(other.title_)), pixels_(std::move(other.pixels_)) {}
    Photo& operator=(Photo&& other) {
        title_ = std::move(other.title_);
        pixels_ = std::move(other.pixels_);
        return *this;
    }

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
    ~Album() { ++closed_albums; }

    void add(Photo photo) { photos_.push_back(std::move(photo)); }

    const std::string& name() const { return name_; }
    const std::vector<Photo>& photos() const { return photos_; }

private:
    std::string name_;
    std::vector<Photo> photos_;
};
