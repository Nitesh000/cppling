// pmr_scratch: Scratch memory for one request
//
// A custom allocator changes the TYPE of a container, so it spreads through all your function signatures. The namespace
// std::pmr ("polymorphic memory resources") solves this. A std::pmr::vector<int> always has the same type. It keeps a
// pointer to a memory resource, an object with virtual functions allocate and deallocate, chosen while the program runs:
//
//     std::byte buffer[1024];                                              // on the stack
//     std::pmr::monotonic_buffer_resource arena(buffer, sizeof buffer);    // an arena on top of it
//     std::pmr::vector<int> numbers(&arena);                               // takes its memory from the buffer
//
// The monotonic_buffer_resource is the arena from the last exercise. When the buffer is full, it continues on the heap,
// so nothing breaks for big inputs. Its memory is released when the resource is destroyed.
//
// The memory resource is passed on to elements that know about pmr: the strings in a std::pmr::vector<std::pmr::string>
// use the arena too. An ordinary std::string doesn't know it, and goes to the heap.
//
// YOUR TASK: both functions run for every request of a busy server, and each one hammers the heap. Let them work in a
// buffer on the stack instead (16 KB are fine).
//   - distinct_words: no use of the heap at all for a text of about 1 KB.
//   - top_word: at most one allocation, for the result.
//   - The copies in the containers must stay copies: normalise() has to change the letters.
//   - Results stay the same, also for texts that need more than your buffer.
//
// Check it:  ./cppling check pmr_scratch
// Stuck?     ./cppling hint pmr_scratch

#pragma once

#include <cctype>
#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <string_view>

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

// How many different words are there? "Sea" and "sea" are the same word.
inline std::size_t distinct_words(std::string_view text) {
    std::set<std::string> seen;
    for (auto w = next_word(text); !w.empty(); w = next_word(text)) {
        std::string word(w);
        normalise(word);
        seen.insert(word);
    }
    return seen.size();
}

// The most frequent word in small letters. If there are several, the first one in the alphabet.
inline std::string top_word(std::string_view text) {
    std::map<std::string, int> counts;
    for (auto w = next_word(text); !w.empty(); w = next_word(text)) {
        std::string word(w);
        normalise(word);
        ++counts[word];
    }
    std::string best;
    int best_count = 0;
    for (const auto& [word, count] : counts)
        if (count > best_count) {
            best = word;
            best_count = count;
        }
    return best;
}
