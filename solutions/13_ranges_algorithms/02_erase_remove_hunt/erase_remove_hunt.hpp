// erase_remove_hunt: solution

#pragma once

#include <algorithm>
#include <map>
#include <string>
#include <vector>

inline void cancel(std::vector<std::string>& guests, const std::string& name) {
    // Since C++20 std::erase does both steps. In older code you will meet the
    // "erase-remove idiom", which means exactly the same:
    //     guests.erase(std::remove(guests.begin(), guests.end(), name), guests.end());
    std::erase(guests, name);
}

inline void adults_only(std::vector<int>& ages) {
    // After an erase the next element moves to position i, and ++i then skipped
    // it. The loop was also slow: every erase moves everything behind it, so
    // many removals cost quadratic time. erase_if passes over the list once.
    std::erase_if(ages, [](int age) { return age < 18; });
}

inline std::vector<std::string> name_tags(std::vector<std::string> guests) {
    // unique only removes equal *neighbours*. Sorting first makes all equal names
    // neighbours. The ranges version returns the rubbish at the end as a range.
    std::ranges::sort(guests);
    const auto rubbish = std::ranges::unique(guests);
    guests.erase(rubbish.begin(), rubbish.end());
    return guests;
}

inline void remove_empty_handed(std::map<std::string, int>& dishes) {
    // Erasing a map element destroys its node, so ++it walked through freed
    // memory. By hand you would write `it = dishes.erase(it)` in one branch and
    // `++it` in the other. erase_if exists for maps and sets as well.
    std::erase_if(dishes, [](const auto& entry) { return entry.second == 0; });
}
