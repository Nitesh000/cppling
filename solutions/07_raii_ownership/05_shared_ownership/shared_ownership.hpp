// shared_ownership: solution

#pragma once

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct Track {
    std::string title;
    int seconds;

    Track(std::string t, int s) : title(std::move(t)), seconds(s) { ++alive; }
    ~Track() { --alive; }
    Track(const Track&) = delete;
    Track& operator=(const Track&) = delete;

    static inline int alive = 0;  // for the tests
};

struct Playlist {
    std::vector<std::shared_ptr<Track>> tracks;

    int seconds() const {
        int sum = 0;
        for (const auto& t : tracks) sum += t->seconds;
        return sum;
    }
};

class Library {
public:
    // The first owner is created together with the object. make_shared also
    // puts the object and the counter into one allocation instead of two.
    void add(const std::string& title, int seconds) {
        tracks_[title] = std::make_shared<Track>(title, seconds);
        // Assigning drops the library's share of an old track by itself.
    }

    // Returning a copy of the shared_ptr adds an owner to the SAME counter.
    std::shared_ptr<Track> get(const std::string& title) const {
        auto it = tracks_.find(title);
        return it == tracks_.end() ? nullptr : it->second;
    }

    void remove(const std::string& title) { tracks_.erase(title); }

private:
    std::map<std::string, std::shared_ptr<Track>> tracks_;
};

// Rules professionals follow:
//  - Start with unique_ptr. Use shared_ptr only if there really is no single
//    owner. "Somebody will clean it up" makes programs hard to understand.
//  - Never build two shared_ptr from one raw pointer. An object that has to
//    hand out shared_ptrs to itself inherits std::enable_shared_from_this and
//    calls shared_from_this().
//  - Functions that only use the track take `const Track&`, not the pointer.
