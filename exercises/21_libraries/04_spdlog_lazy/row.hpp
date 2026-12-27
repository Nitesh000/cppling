#pragma once

#include <string>
#include <vector>

struct Row {
    int id = 0;
    std::vector<std::string> cells;

    // Imagine that this takes a long time.
    std::string dump() const {
        ++dumps;
        std::string text = "{id " + std::to_string(id);
        for (const auto& cell : cells) text += ", '" + cell + "'";
        return text + "}";
    }

    static inline int dumps = 0;  // how often dump() ran
};
