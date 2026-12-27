// spatial_hash: solution

#pragma once

#include "circle.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

using Pair = std::pair<std::size_t, std::size_t>;

struct Cell {
    std::int64_t x = 0, y = 0;
    bool operator==(const Cell&) const = default;
};

struct CellHash {
    std::size_t operator()(const Cell& c) const {
        // Two big odd numbers spread neighbours over the table. A plain x ^ y would
        // give the same hash to a whole diagonal.
        const auto x = static_cast<std::uint64_t>(c.x) * 0x9E3779B97F4A7C15u;
        const auto y = static_cast<std::uint64_t>(c.y) * 0xC2B2AE3D27D4EB4Fu;
        const auto h = x ^ (y << 1);
        return static_cast<std::size_t>(h ^ (h >> 32));
    }
};

inline std::vector<Pair> find_touching(const std::vector<Circle>& circles) {
    std::vector<Pair> result;
    if (circles.empty()) return result;

    // Two circles touch if their centres are at most r1 + r2 apart, so a cell of
    // twice the biggest radius is enough to need only direct neighbours. One giant
    // among many small things spoils this. Then you need a tree (quadtree, BVH).
    double biggest = 0;
    for (const auto& c : circles) biggest = std::max(biggest, c.radius);
    const double size = biggest > 0 ? 2 * biggest : 1;

    // floor, not a cast: a cast rounds towards 0, and the cells left and right of
    // zero would melt into one.
    const auto cell_of = [size](const Circle& c) {
        return Cell{static_cast<std::int64_t>(std::floor(c.x / size)),
                    static_cast<std::int64_t>(std::floor(c.y / size))};
    };

    // Look for partners BEFORE putting the circle into the grid. So each circle only
    // meets those with a smaller index, and each pair is found exactly once.
    std::unordered_map<Cell, std::vector<std::size_t>, CellHash> grid;
    grid.reserve(circles.size());
    for (std::size_t i = 0; i < circles.size(); ++i) {
        const Cell home = cell_of(circles[i]);
        for (std::int64_t dx = -1; dx <= 1; ++dx) {
            for (std::int64_t dy = -1; dy <= 1; ++dy) {
                const auto it = grid.find({home.x + dx, home.y + dy});
                if (it == grid.end()) continue;
                for (std::size_t other : it->second)
                    if (touches(circles[other], circles[i])) result.emplace_back(other, i);
            }
        }
        grid[home].push_back(i);
    }
    // The order so far depends on the grid. Sorting makes it reproducible.
    std::sort(result.begin(), result.end());
    return result;
}
