// pmr_scratch: solution

#pragma once

#include <array>
#include <cctype>
#include <cstddef>
#include <map>
#include <memory_resource>
#include <set>
#include <string>
#include <string_view>
#include <utility>

// Cuts the next word off the front of `text`. Empty when there is none left.
inline std::string_view next_word(std::string_view& text) {
    const auto start = text.find_first_not_of(" \n");
    if (start == std::string_view::npos) return {};
    text.remove_prefix(start);
    const auto word = text.substr(0, text.find_first_of(" \n"));
    text.remove_prefix(word.size());
    return word;
}

// Works for std::string and std::pmr::string.
template <class String>
void normalise(String& word) {
    for (char& c : word) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

// Buffer and arena in one object. The order of the members matters: the arena must be destroyed before its buffer.
// Threads have a limited stack (512 KB on macOS), so keep such buffers modest, or make them thread_local.
class Scratch {
public:
    std::pmr::memory_resource* get() { return &arena_; }

private:
    alignas(std::max_align_t) std::array<std::byte, 16 * 1024> buffer_;  // not initialised: zeroing 16 KB takes time
    std::pmr::monotonic_buffer_resource arena_{buffer_.data(), buffer_.size()};
};

// How many different words are there? "Sea" and "sea" are the same word.
inline std::size_t distinct_words(std::string_view text) {
    Scratch scratch;
    std::pmr::set<std::pmr::string> seen(scratch.get());
    for (auto w = next_word(text); !w.empty(); w = next_word(text)) {
        // A pmr string made without a resource takes the default one: the heap. The compiler can't warn about that.
        std::pmr::string word(w, scratch.get());
        normalise(word);
        // Moving is free here, because both use the same resource. With different ones, "moving" copies the letters.
        seen.insert(std::move(word));
    }
    return seen.size();
}

// The most frequent word in small letters. If there are several, the first one in the alphabet.
inline std::string top_word(std::string_view text) {
    Scratch scratch;
    std::pmr::map<std::pmr::string, int> counts(scratch.get());
    for (auto w = next_word(text); !w.empty(); w = next_word(text)) {
        std::pmr::string word(w, scratch.get());
        normalise(word);
        ++counts[std::move(word)];
    }
    // Remember where the winner is, and copy it once at the end.
    std::string_view best;
    int best_count = 0;
    for (const auto& [word, count] : counts)
        if (count > best_count) {
            best = word;
            best_count = count;
        }
    // The result must leave the arena, because the arena dies with this function. Returning a std::pmr::string that
    // points into it would be a dangling pointer in disguise.
    return std::string(best);
}
