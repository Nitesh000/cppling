// hash_tuning: solution

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>

struct Cell {
    int x = 0;
    int y = 0;
    bool operator==(const Cell&) const = default;
};

struct CellHash {
    std::size_t operator()(const Cell& c) const {
        // In most libraries, std::hash<int> returns the number itself, so it mixes nothing. First pack both numbers side by
        // side: no two cells have the same 64 bits. Then mix them, so that every input bit influences every output bit.
        std::uint64_t h = (std::uint64_t(std::uint32_t(c.x)) << 32) | std::uint32_t(c.y);
        // The finisher of splitmix64, a well-known mixer. Each step can be undone, so different inputs stay different. A
        // multiplication carries bits upwards, the shift brings them down again.
        h = (h ^ (h >> 30)) * 0xbf58476d1ce4e5b9;
        h = (h ^ (h >> 27)) * 0x94d049bb133111eb;
        return static_cast<std::size_t>(h ^ (h >> 31));
    }
};

class WordCounter {
public:
    explicit WordCounter(std::size_t expected) { counts_.reserve(expected); }

    void add(std::string_view word) {
        // One search in the usual case, and the string is created only for a new word. operator[] and try_emplace can't
        // take a string_view before C++26.
        if (const auto it = counts_.find(word); it != counts_.end())
            ++it->second;
        else
            counts_.emplace(word, 1);
    }

    int count(std::string_view word) const {
        const auto it = counts_.find(word);
        return it == counts_.end() ? 0 : it->second;
    }

    std::size_t size() const { return counts_.size(); }

private:
    // Works for std::string, std::string_view and const char*: all of them convert to a string_view for free.
    struct TextHash {
        using is_transparent = void;
        std::size_t operator()(std::string_view s) const { return std::hash<std::string_view>{}(s); }
    };

    // std::equal_to<> with empty brackets is transparent already.
    // std::unordered_map must keep each element in a node of its own. "Flat" maps such as absl::flat_hash_map or
    // boost::unordered_flat_map don't, and are often 2 to 3 times faster. You'll build one in the next chapter.
    std::unordered_map<std::string, int, TextHash, std::equal_to<>> counts_;
};
