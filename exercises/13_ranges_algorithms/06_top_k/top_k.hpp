// top_k: Don't sort what nobody reads
//
// A game shows its ten best players. The code below gives the right answer, but
// it sorts all 100 000 players to show ten of them. Sorting n elements needs about
// n * log2(n) comparisons. If you need less than a fully sorted list, ask for less:
//
//     std::ranges::partial_sort(v, v.begin() + 3);   // the 3 smallest, sorted, in front
//     std::ranges::nth_element(v, v.begin() + 3);    // only v[3] is in its right place,
//                                                    // smaller ones before, bigger ones after
//
// And if the elements arrive one by one, keep a *heap* of the best k. A heap is a
// vector ordered just enough to find one extreme at once and replace it in about
// log2(k) steps:
//
//            [ worst of the best k ]      <- the only one a newcomer must beat
//              /               \.
//         [better]           [better]     std::priority_queue, or push_heap/pop_heap
//
// YOUR TASK: make the three parts faster, without changing their results. The
// tests count comparisons, so all comparisons must go through `better`. Leave
// Player and `better` as they are.
//
// Check it:  ./cppling check top_k
// Stuck?     ./cppling hint top_k

#pragma once

#include <algorithm>
#include <cstddef>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct Player {
    std::string name;
    int score = 0;
};

inline long comparisons = 0;

// Is a better than b? A higher score wins; with equal scores the name decides.
inline bool better(const Player& a, const Player& b) {
    ++comparisons;
    return a.score != b.score ? a.score > b.score : a.name < b.name;
}

// The best k players, best first. All players if there are fewer than k.
inline std::vector<Player> best(std::vector<Player> players, std::size_t k) {
    std::ranges::sort(players, better);
    if (players.size() > k) players.resize(k);
    return players;
}

// The player in the middle of the ranking: position size / 2, best first.
// Throws std::invalid_argument when there are no players.
inline Player median(std::vector<Player> players) {
    if (players.empty()) throw std::invalid_argument("median of no players");
    std::ranges::sort(players, better);
    return players[players.size() / 2];
}

// Players arrive one at a time. At any moment we can ask for the best k so far.
class Leaderboard {
public:
    explicit Leaderboard(std::size_t k) : k_(k) {}

    void add(Player player) {
        players_.push_back(std::move(player));
        std::ranges::sort(players_, better);
        if (players_.size() > k_) players_.resize(k_);
    }

    // Best first.
    std::vector<Player> ranking() const { return players_; }

private:
    std::size_t k_;
    std::vector<Player> players_;
};
