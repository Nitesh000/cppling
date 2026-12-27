// dangling: solution

#include "dangling.hpp"

#include <algorithm>
#include <string>
#include <vector>

// Return a value, not a reference to a local variable. That isn't slow: the
// compiler builds the string directly in its new place, or moves it.
//
// A `static std::string name` would silence the sanitizer, but then all callers
// share one string, and the second call changes the result of the first.
std::string full_name(const std::string& first, const std::string& last) {
    return first + " " + last;
}

std::string badge(const std::string& name) {
    // `"Dr. " + name` creates a new, unnamed string. A string_view doesn't keep
    // it alive, a std::string stores it. The rule: a view may look at something
    // that has an owner, never at a result that nobody keeps.
    const std::string title = "Dr. " + name;
    return "[" + title + "]";
}

int best_bonus(const std::vector<int>& scores) {
    // `bonus` is a new variable in every round. Remember its value, not its
    // address. For a small thing like an int, a pointer has no advantage.
    if (scores.empty()) return 0;
    int best = std::min(scores[0] * 2, 100);
    for (int score : scores) best = std::max(best, std::min(score * 2, 100));
    return best;
}

std::string banish(Ghost* ghost) {
    // First take what you need, then delete.
    const std::string farewell = "Goodbye, " + ghost->name + "!";
    delete ghost;
    return farewell;
    // The next chapter shows std::unique_ptr, which deletes at the closing brace
    // by itself. Then this order can't go wrong.
}
