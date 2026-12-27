// shared_ownership: Two owners who never met
//
// Sometimes several parts of a program need the same object, and nobody knows
// who will be the last one. std::shared_ptr counts its owners. Every copy adds
// one, every destructor removes one, and at zero the object is deleted.
//
//     auto a = std::make_shared<Song>("Help!");    // 1 owner
//     auto b = a;                                  // 2 owners, one Song
//     a.reset();                                   // 1 owner, the Song lives on
//
//       a ──┐
//           ├──► [ count: 2 | Song ]
//       b ──┘
//
// The counter lives next to the object. Copies of a shared_ptr know it. A
// shared_ptr made from a RAW pointer knows nothing and starts a new counter.
//
// The music library below crashes: a track is deleted more than once.
//
// YOUR TASK: repair Library so that the library and the playlists really share
// each track.
//   - A track lives as long as the library or any playlist holds it.
//   - Removing a track from the library doesn't disturb the playlists.
//   - Keep the public functions as they are. No `new` and no `delete`.
//
// Check it:  ./cppling check shared_ownership
// Stuck?     ./cppling hint shared_ownership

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
    // Adds a track. One with the same title is replaced.
    void add(const std::string& title, int seconds) {
        remove(title);
        tracks_[title] = new Track(title, seconds);
    }

    // Returns the track, or an empty pointer if the title is unknown.
    std::shared_ptr<Track> get(const std::string& title) const {
        auto it = tracks_.find(title);
        if (it == tracks_.end()) return nullptr;
        return std::shared_ptr<Track>(it->second);
    }

    void remove(const std::string& title) {
        auto it = tracks_.find(title);
        if (it == tracks_.end()) return;
        delete it->second;
        tracks_.erase(it);
    }

private:
    std::map<std::string, Track*> tracks_;
};
