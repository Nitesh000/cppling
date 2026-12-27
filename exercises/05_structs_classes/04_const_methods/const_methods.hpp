// const_methods: Look, don't touch
//
// Functions often take an object as `const Thing&`: no copy, and a promise not
// to change it. The compiler enforces that promise, so it only allows methods
// that promise the same. The promise is the word `const` after the brackets:
//
//     class Lamp {
//     public:
//         bool is_on() const { return on_; }   // only looks
//         void press() { on_ = !on_; }         // changes the lamp
//         ...
//     };
//
//     void print(const Lamp& lamp) {
//         lamp.is_on();    // fine
//         lamp.press();    // doesn't compile
//     }
//
// A method that returns a reference to a member needs care too. A plain
// reference is an open door: the caller can change the member through it. A
// `const std::vector<int>&` lets the caller look, and still copies nothing.
//
// YOUR TASK: make the file compile. Add `const` where it belongs, and only
// there. The function `describe` is right as it is, so don't change it. `songs()`
// must not copy the songs, and nobody may change them through it.
//
// Check it:  ./cppling check const_methods
// Stuck?     ./cppling hint const_methods

#pragma once

#include <cstddef>
#include <string>
#include <vector>

class Playlist {
public:
    explicit Playlist(const std::string& name) : name_(name) {}

    const std::string& name() { return name_; }

    void add(const std::string& song) { songs_.push_back(song); }

    std::size_t size() { return songs_.size(); }

    bool contains(const std::string& song) {
        for (const std::string& s : songs_) {
            if (s == song) return true;
        }
        return false;
    }

    std::vector<std::string>& songs() { return songs_; }

private:
    std::string name_;
    std::vector<std::string> songs_;
};

// Returns something like "Morning (2 songs): Sunrise, Coffee".
inline std::string describe(const Playlist& list) {
    std::string text = list.name() + " (" + std::to_string(list.size()) + " songs)";
    std::string separator = ": ";
    for (const std::string& song : list.songs()) {
        text += separator + song;
        separator = ", ";
    }
    return text;
}
