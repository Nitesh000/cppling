// leaderboard: Let the library do the loop
//
// The header <algorithm> has more than a hundred ready-made loops. The newer
// ones live in `std::ranges` and take the whole container:
//
//     std::vector<int> v{3, 1, 2};
//     std::ranges::sort(v);                                        // 1 2 3
//     std::ranges::count_if(v, [](int n) { return n > 1; })        // 2
//     std::ranges::any_of(v, [](int n) { return n == 7; })         // false
//     auto it = std::ranges::find(v, 2);   // a position, v.end() if missing
//
// `sort` accepts a lambda that answers one question: "must a come before b?"
//
//     // shortest word first
//     std::ranges::sort(words, [](const std::string& a, const std::string& b) {
//         return a.size() < b.size();
//     });
//
// The answer for two equal elements must be false. So never use <= or >= here:
// that breaks the sorting, and can even crash.
//
// YOUR TASK: write the four functions with algorithms instead of loops of your
// own. (`names` may need one simple loop.)
//
// Check it:  ./cppling check leaderboard
// Stuck?     ./cppling hint leaderboard

#pragma once

#include <algorithm>
#include <string>
#include <vector>

struct Player {
    std::string name;
    int score = 0;
};

// Returns the players with the highest score first. Players with the same score
// are in alphabetical order. (`players` is a copy, so you may sort it.)
inline std::vector<Player> ranking(std::vector<Player> players) {
    // TODO
    return players;
}

// Returns how many players have at least this score.
inline int count_at_least(const std::vector<Player>& players, int score) {
    // TODO
    return -1 - score - static_cast<int>(players.size());
}

// Returns the score of the player with that name, or -1 when nobody has it.
inline int score_of(const std::vector<Player>& players, const std::string& name) {
    // TODO
    return players.empty() ? 0 : static_cast<int>(name.size());
}

// Returns all names, sorted, and each name only once.
inline std::vector<std::string> names(const std::vector<Player>& players) {
    // TODO
    return {"TODO", std::to_string(players.size())};
}
