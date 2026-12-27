// erase_remove_hunt: Bug hunt: The guests who wouldn't leave
//
// Algorithms work on iterators. An iterator can read and write elements, but it
// knows nothing about the container behind it, so an algorithm can never make a
// container smaller. This surprises everybody once:
//
//     std::vector<int> v{1, 0, 2, 0};
//     auto new_end = std::remove(v.begin(), v.end(), 0);   // v: 1 2 ? ?
//
// `remove` only moves the elements that stay to the front, and returns where they
// end. Behind that place there is rubbish. Really erasing is the job of the
// container. `std::unique` works in the same way.
//
// YOUR TASK: the guest list of a party has four functions, and none of them
// works properly. Run the check, read what goes wrong, and repair them. Don't
// change what the functions promise in their comments.
//
// Check it:  ./cppling check erase_remove_hunt
// Stuck?     ./cppling hint erase_remove_hunt

#pragma once

#include <algorithm>
#include <map>
#include <string>
#include <vector>

// Takes every guest with this name off the list. The others keep their order.
inline void cancel(std::vector<std::string>& guests, const std::string& name) {
    std::remove(guests.begin(), guests.end(), name);
}

// Takes everybody younger than 18 off the list. The others keep their order.
inline void adults_only(std::vector<int>& ages) {
    for (std::size_t i = 0; i < ages.size(); ++i) {
        if (ages[i] < 18) ages.erase(ages.begin() + static_cast<std::ptrdiff_t>(i));
    }
}

// Every name once, in alphabetical order.
inline std::vector<std::string> name_tags(std::vector<std::string> guests) {
    guests.erase(std::unique(guests.begin(), guests.end()), guests.end());
    std::ranges::sort(guests);
    return guests;
}

// Removes everybody who brings nothing (0 dishes) from the buffet plan.
inline void remove_empty_handed(std::map<std::string, int>& dishes) {
    for (auto it = dishes.begin(); it != dishes.end(); ++it) {
        if (it->second == 0) dishes.erase(it);
    }
}
