// phone_book: solution

#pragma once

#include <map>
#include <string>
#include <vector>

using PhoneBook = std::map<std::string, std::string>;

inline std::string look_up(const PhoneBook& book, const std::string& name) {
    // find searches once. `if (book.contains(name)) return book.at(name);` is
    // just as correct and easy to read, but searches twice.
    const auto it = book.find(name);
    if (it == book.end()) return "unknown";
    return it->second;
}

inline bool rename_entry(PhoneBook& book, const std::string& from, const std::string& to) {
    // Check everything first, change afterwards. That way a failed call leaves
    // the book exactly as it was.
    if (!book.contains(from) || book.contains(to)) return false;
    // A key inside a map can't be changed, because the map is sorted by it. So
    // we add a new pair and remove the old one.
    book[to] = book.at(from);
    book.erase(from);
    return true;
    // For experts: book.extract(from) takes the pair out of the map, lets you
    // change its key, and book.insert puts it back without copying the value.
}

inline std::map<std::string, int> count_words(const std::vector<std::string>& words) {
    std::map<std::string, int> counts;
    // Here the "trap" is a gift: a new word starts with 0 and becomes 1.
    for (const std::string& word : words) ++counts[word];
    return counts;
}

inline std::map<std::string, std::vector<std::string>> by_number(const PhoneBook& book) {
    std::map<std::string, std::vector<std::string>> names;
    // The same trick with vectors: a new number starts with an empty list. The
    // book is sorted by name, so each list is in alphabetical order for free.
    for (const auto& [name, number] : book) names[number].push_back(name);
    return names;
}
