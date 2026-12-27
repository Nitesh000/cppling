// const_methods: solution

#pragma once

#include <cstddef>
#include <string>
#include <vector>

class Playlist {
public:
    explicit Playlist(const std::string& name) : name_(name) {}

    // The first const protects the string we give out, the last one is the
    // promise not to change the playlist. They are independent.
    const std::string& name() const { return name_; }

    // The only method that changes something, so the only one without const.
    void add(const std::string& song) { songs_.push_back(song); }

    std::size_t size() const { return songs_.size(); }

    bool contains(const std::string& song) const {
        for (const std::string& s : songs_) {
            if (s == song) return true;
        }
        return false;
    }

    // Inside a const method all members are const. So with only the const at the
    // end, the compiler refuses to return a plain reference to songs_, and asks
    // for the one at the front.
    const std::vector<std::string>& songs() const { return songs_; }

private:
    std::string name_;
    std::vector<std::string> songs_;
};

inline std::string describe(const Playlist& list) {
    std::string text = list.name() + " (" + std::to_string(list.size()) + " songs)";
    std::string separator = ": ";
    for (const std::string& song : list.songs()) {
        text += separator + song;
        separator = ", ";
    }
    return text;
}

// The habit of professionals: write const on every method first, and remove it
// only when the method must change the object. Adding it later is painful,
// because each const method can only call other const methods.
