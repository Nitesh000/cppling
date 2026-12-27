// leaderboard: solution

#pragma once

#include <algorithm>
#include <string>
#include <vector>

struct Player {
    std::string name;
    int score = 0;
};

inline std::vector<Player> ranking(std::vector<Player> players) {
    std::ranges::sort(players, [](const Player& a, const Player& b) {
        // First the more important question. Only when it is a draw, the next.
        if (a.score != b.score) return a.score > b.score;
        return a.name < b.name;
    });
    return players;
    // For one single criterion there is an even shorter form, a "projection":
    //     std::ranges::sort(players, std::ranges::greater{}, &Player::score);
}

inline int count_at_least(const std::vector<Player>& players, int score) {
    // [score] captures the parameter, so that the lambda can use it. The result
    // of count_if is a wide integer type, hence the cast.
    return static_cast<int>(std::ranges::count_if(players, [score](const Player& p) { return p.score >= score; }));
}

inline int score_of(const std::vector<Player>& players, const std::string& name) {
    // [&name] captures by reference: no copy of the text. That's safe because
    // the lambda is gone before `name` is.
    const auto it = std::ranges::find_if(players, [&name](const Player& p) { return p.name == name; });
    if (it == players.end()) return -1;  // always check before using ->
    return it->score;
}

inline std::vector<std::string> names(const std::vector<Player>& players) {
    std::vector<std::string> result;
    for (const Player& p : players) result.push_back(p.name);

    // unique only removes repetitions that are neighbours, so sort first. It
    // moves the leftovers to the end and returns that part, for us to erase.
    std::ranges::sort(result);
    const auto leftovers = std::ranges::unique(result);
    result.erase(leftovers.begin(), leftovers.end());
    return result;
    // A std::set<std::string> is sorted and unique by itself: insert all the
    // names and copy them to a vector. A bit slower, but very easy to read.
}
