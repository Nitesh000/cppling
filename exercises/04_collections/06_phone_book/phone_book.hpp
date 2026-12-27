// phone_book: The phone book
//
// A `std::map` stores pairs: a key, and the value that belongs to it. Each key
// exists once, and the map keeps them sorted.
//
//     std::map<std::string, int> ages;
//     ages["Ada"] = 36;               // adds Ada, or changes the value
//     ages.at("Ada")                  // 36, throws when the key is missing
//     ages.contains("Bob")            // false
//     ages.erase("Ada");              // removes the pair, if there is one
//     for (const auto& [name, age] : ages) { ... }
//
// There is a trap: `ages["Bob"]` on a missing key ADDS Bob, with the value 0 (or
// "" for text). That is handy for counting, and nasty when you only wanted to
// look. This is also why `[]` doesn't compile on a const map.
//
// `ages.find("Ada")` returns a position (an iterator). When the key is missing,
// it equals `ages.end()`. Otherwise `it->first` is the key, `it->second` the value.
//
// YOUR TASK: write the four functions.
//
// Check it:  ./cppling check phone_book
// Stuck?     ./cppling hint phone_book

#pragma once

#include <map>
#include <string>
#include <vector>

using PhoneBook = std::map<std::string, std::string>;  // name -> number

// Returns the number of that person, or "unknown".
inline std::string look_up(const PhoneBook& book, const std::string& name) {
    // TODO
    return book.empty() ? name : "";
}

// Gives the entry of `from` the new name `to`. The number stays the same.
// Returns false and changes nothing when `from` doesn't exist or `to` is taken.
inline bool rename_entry(PhoneBook& book, const std::string& from, const std::string& to) {
    // TODO
    return book.contains(from) && book.contains(to);
}

// Counts how often each word occurs in the list.
inline std::map<std::string, int> count_words(const std::vector<std::string>& words) {
    // TODO
    return {{"TODO", static_cast<int>(words.size())}};
}

// Turns the book around: from number to the names that share it.
// The names of one number are in alphabetical order.
inline std::map<std::string, std::vector<std::string>> by_number(const PhoneBook& book) {
    // TODO
    return {{"TODO", {std::to_string(book.size())}}};
}
