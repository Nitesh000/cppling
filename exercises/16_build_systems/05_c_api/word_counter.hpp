#pragma once

#include <cstddef>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>

// The C++ library behind the C interface.
class WordCounter {
public:
    // Throws std::length_error if a word has more than 30 characters.
    void add(const std::string& text) {
        std::istringstream in(text);
        for (std::string word; in >> word;) {
            if (word.size() > 30) throw std::length_error("word too long: " + word);
            ++counts_[word];
        }
    }

    std::size_t count(const std::string& word) const {
        auto it = counts_.find(word);
        return it == counts_.end() ? 0 : it->second;
    }

private:
    std::map<std::string, std::size_t> counts_;
};
