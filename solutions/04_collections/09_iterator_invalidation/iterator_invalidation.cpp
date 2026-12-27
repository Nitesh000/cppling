// iterator_invalidation: solution

#include "iterator_invalidation.hpp"

#include <map>
#include <string>
#include <vector>

void remove_cancelled(std::vector<std::string>& guests, const std::string& cancelled) {
    // std::erase (since C++20) removes all equal elements in one go. It is short,
    // it is fast, and it can't be written wrongly. For a condition instead of a
    // value there is std::erase_if.
    std::erase(guests, cancelled);

    // The loop would be correct like this. erase returns the position of the
    // element that moved into the gap, and we only step on when nothing was
    // erased:
    //     for (auto it = guests.begin(); it != guests.end();) {
    //         if (*it == cancelled) it = guests.erase(it);
    //         else ++it;
    //     }
    // But each erase moves all later elements, which is slow in long lists.
}

void add_friends(std::vector<std::string>& guests, int count) {
    // A copy, not a reference: push_back may move all guests to new memory, and
    // a reference would still point to the old place. Calling reserve() first
    // would help as well, but the next change of this code breaks it easily.
    const std::string first = guests.front();
    for (int i = 0; i < count; ++i) {
        guests.push_back("friend of " + first);
    }
}

int check_out(std::map<int, int>& nights_by_room) {
    // erase_if works for maps too, and returns the number of removed pairs. The
    // old loop asked an iterator for its neighbour (++it) after its element was
    // destroyed.
    return static_cast<int>(std::erase_if(nights_by_room, [](const auto& room) { return room.second == 0; }));
}
