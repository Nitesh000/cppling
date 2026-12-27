// spatial_hash: Only ask your neighbours
//
// 5000 things fly around. Which of them touch? Comparing each with every other
// one needs 12 million checks, in every frame. But something in the left corner
// can't touch anything in the right corner, so most of these checks are a waste.
//
// A SPATIAL HASH puts a grid over the world. Each thing goes into the cell of its
// centre, and is only compared with things in its own cell and the 8 around it:
//
//     +----+----+----+
//     |    | b  |    |      a is compared with b and c, but not with d
//     +----+----+----+      if a cell is at least as wide as the biggest
//     |  c | a  |    |  d   circle, nothing further away can touch a
//     +----+----+----+
//     |    |    |    |
//     +----+----+----+
//
// The world may have no borders: a hash map with the cell as its key only stores
// the cells that are in use.
//
// YOUR TASK: `find_touching` in this file is correct but compares everything. Make
// it use a grid. The result stays the same: pairs of indexes with first < second,
// sorted, each pair once. Decide "do they touch" only with `touches` from
// circle.hpp, which counts how often you call it.
//
// Check it:  ./cppling check spatial_hash
// Stuck?     ./cppling hint spatial_hash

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

inline std::vector<Pair> find_touching(const std::vector<Circle>& circles) {
    std::vector<Pair> result;
    for (std::size_t i = 0; i < circles.size(); ++i)
        for (std::size_t j = i + 1; j < circles.size(); ++j)
            if (touches(circles[i], circles[j])) result.emplace_back(i, j);
    return result;
}
