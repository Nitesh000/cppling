// top_k: solution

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

inline bool better(const Player& a, const Player& b) {
    ++comparisons;
    return a.score != b.score ? a.score > b.score : a.name < b.name;
}

inline std::vector<Player> best(std::vector<Player> players, std::size_t k) {
    // partial_sort keeps a heap of k elements and passes over the rest once. For
    // small k that is close to n comparisons. std::min protects us from an
    // iterator behind the end. For big k, nth_element followed by sorting the
    // front part is often faster still: measure.
    k = std::min(k, players.size());
    std::ranges::partial_sort(players, players.begin() + static_cast<std::ptrdiff_t>(k), better);
    players.resize(k);
    return players;
}

inline Player median(std::vector<Player> players) {
    if (players.empty()) throw std::invalid_argument("median of no players");
    // nth_element works like quicksort, but follows only the half that contains
    // the wanted position. On average the work is proportional to n.
    const auto middle = players.begin() + static_cast<std::ptrdiff_t>(players.size() / 2);
    std::ranges::nth_element(players, middle, better);
    return std::move(*middle);
}

class Leaderboard {
public:
    explicit Leaderboard(std::size_t k) : k_(k) {}

    void add(Player player) {
        if (k_ == 0) return;
        if (heap_.size() < k_) {
            heap_.push(std::move(player));
        } else if (better(player, heap_.top())) {  // one comparison for most players
            heap_.pop();
            heap_.push(std::move(player));
        }
    }

    std::vector<Player> ranking() const {
        // A priority_queue can only be read by emptying it, so we empty a copy.
        // Asking is now slower than before, but adding happens far more often.
        // Knowing which operation is the frequent one decides such designs.
        auto copy = heap_;
        std::vector<Player> out;
        out.reserve(copy.size());
        for (; !copy.empty(); copy.pop()) out.push_back(copy.top());
        std::ranges::reverse(out);
        return out;
    }

private:
    std::size_t k_;
    // priority_queue has the *largest* on top. With `better` as "less than", the
    // largest is the worst player, exactly the one who must leave first.
    std::priority_queue<Player, std::vector<Player>, decltype(&better)> heap_{&better};
};
