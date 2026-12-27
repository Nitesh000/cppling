// optional_values: Maybe a value
//
// Not finding something is often no error at all. `std::optional<T>` holds
// either a T or nothing, and the type tells every reader about it:
//
//     std::optional<int> first_even(const std::vector<int>& v) {
//         for (int x : v)
//             if (x % 2 == 0) return x;
//         return std::nullopt;                  // nothing
//     }
//
//     if (auto x = first_even(v)) use(*x);      // * reads the value
//     int n = first_even(v).value_or(0);        // or a replacement
//
// C++23 can chain steps. An empty optional skips all of them:
//
//     .transform(f)   f takes the value and returns a new value
//     .and_then(f)    f takes the value and returns an optional
//     .or_else(f)     f is called when there is nothing, returns an optional
//
// Before optional, people returned -1 or "" for "nothing", and sooner or later
// somebody calculated with the -1.
//
// YOUR TASK: write the four functions.
//   1. find_member returns the member with that name, or nothing.
//   2. domain_of returns the part after the @ of an email address, or nothing
//      if there is no @ or nothing behind it.
//   3. domain_of_member combines both: nothing if the member doesn't exist or
//      has no email address.
//   4. points_after_bonus returns the member's points plus 10, or 0 for
//      somebody who isn't a member.
//   Try to write 3 and 4 as one chain, without `if`.
//
// Check it:  ./cppling check optional_values
// Stuck?     ./cppling hint optional_values

#pragma once

#include <optional>
#include <string>
#include <vector>

struct Member {
    std::string name;
    std::optional<std::string> email;
    int points = 0;
};

inline std::optional<Member> find_member(const std::vector<Member>& members, const std::string& name) {
    (void)members, (void)name;  // TODO
    return std::nullopt;
}

inline std::optional<std::string> domain_of(const std::string& email) {
    (void)email;  // TODO
    return std::nullopt;
}

inline std::optional<std::string> domain_of_member(const std::vector<Member>& members, const std::string& name) {
    (void)members, (void)name;  // TODO
    return std::nullopt;
}

inline int points_after_bonus(const std::vector<Member>& members, const std::string& name) {
    (void)members, (void)name;  // TODO
    return -1;
}
