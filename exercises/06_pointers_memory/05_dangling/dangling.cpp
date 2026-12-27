// dangling: Bug hunt: the ghost house
//
// A pointer doesn't notice when its target dies. It keeps the old address, and
// whatever is there now is garbage. Such a pointer is called "dangling". The
// same can happen to references and to a std::string_view.
//
//     int* p = nullptr;
//     {
//         int coins = 5;
//         p = &coins;
//     }                    // coins is gone
//     *p                   // dangling!
//
// Who dies when?
//   - a local variable:       at the `}` of its block
//   - an unnamed result such as `a + b`:   at the `;` of its statement
//   - something from `new`:   at its `delete`
//
// These bugs are nasty, because the program often seems to work, until one day it
// doesn't. The sanitizers in this course find them for you. Their words are
// "use-after-scope", "use-after-return" and "use-after-free", followed by the
// line. The compiler sometimes warns too.
//
// YOUR TASK: each of the four functions looks at something dead. Repair them one
// by one. What they return must fit the comments. Change dangling.hpp as well if
// you need another result type.
//
// Check it:  ./cppling check dangling
// Stuck?     ./cppling hint dangling

#include "dangling.hpp"

#include <string>
#include <string_view>
#include <vector>

// "Ada" and "Lovelace" become "Ada Lovelace".
const std::string& full_name(const std::string& first, const std::string& last) {
    std::string name = first + " " + last;
    return name;
}

// "Ada" becomes "[Dr. Ada]".
std::string badge(const std::string& name) {
    std::string_view title = "Dr. " + name;
    std::string text = "[";
    text += title;
    text += "]";
    return text;
}

// Every score gives a bonus of twice its value, but at most 100. Returns the
// highest bonus, or 0 when there are no scores.
int best_bonus(const std::vector<int>& scores) {
    const int* best = nullptr;
    for (int score : scores) {
        int bonus = score * 2;
        if (bonus > 100) bonus = 100;
        if (best == nullptr || bonus > *best) best = &bonus;
    }
    return best == nullptr ? 0 : *best;
}

// Destroys a ghost that was made with `new`, and returns "Goodbye, <name>!".
std::string banish(Ghost* ghost) {
    delete ghost;
    return "Goodbye, " + ghost->name + "!";
}
