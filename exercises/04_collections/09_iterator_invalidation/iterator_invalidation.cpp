// iterator_invalidation: Bug hunt: the vanishing guests
//
// An iterator is a position inside a container. `v.begin()` is the first one,
// `v.end()` is the place AFTER the last element, `*it` is the element there and
// `++it` goes one step further.
//
// Positions and references don't survive every change of the container:
//
//     vector with room for 3:   [ a | b | c ]
//                                 ^ it
//     push_back(d) needs more room, so everything moves to a new home:
//                               [ a | b | c | d |   |   ]
//     `it` still points to the old home, which is gone.
//
// In a vector, `erase` moves all later elements one place forward. In a map,
// only the position of the erased element becomes invalid.
//
// The programs below come from a hotel. Guests complain about lost bookings, and
// sometimes everything crashes.
//
// YOUR TASK: find and repair the bugs in the three functions. Run the check and
// read the report: a "sanitizer" watches the memory while the tests run, and
// names the line where something went wrong. Keep what the functions promise.
//
// Check it:  ./cppling check iterator_invalidation
// Stuck?     ./cppling hint iterator_invalidation

#include "iterator_invalidation.hpp"

#include <map>
#include <string>
#include <vector>

// Removes every guest who has cancelled.
void remove_cancelled(std::vector<std::string>& guests, const std::string& cancelled) {
    for (auto it = guests.begin(); it != guests.end(); ++it) {
        if (*it == cancelled) guests.erase(it);
    }
}

// The first guest brings friends: adds "friend of X" to the end of the list,
// `count` times, where X is the name of the first guest. The list is not empty.
void add_friends(std::vector<std::string>& guests, int count) {
    const std::string& first = guests.front();
    for (int i = 0; i < count; ++i) {
        guests.push_back("friend of " + first);
    }
}

// Removes all rooms where no nights are left. Returns how many were removed.
int check_out(std::map<int, int>& nights_by_room) {
    int removed = 0;
    for (auto it = nights_by_room.begin(); it != nights_by_room.end(); ++it) {
        if (it->second == 0) {
            nights_by_room.erase(it);
            ++removed;
        }
    }
    return removed;
}
