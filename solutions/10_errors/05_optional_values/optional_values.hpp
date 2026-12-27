// optional_values: solution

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
    // This copies the member. For large objects you would return a pointer
    // (`const Member*`, nullptr for nothing): std::optional<Member&> only
    // arrives with C++26.
    for (const Member& m : members)
        if (m.name == name) return m;
    return std::nullopt;
}

inline std::optional<std::string> domain_of(const std::string& email) {
    auto at = email.find('@');
    if (at == std::string::npos || at + 1 == email.size()) return std::nullopt;
    return email.substr(at + 1);
}

inline std::optional<std::string> domain_of_member(const std::vector<Member>& members, const std::string& name) {
    // Both steps may come back empty-handed, so both use and_then. With
    // transform the result would be an optional inside an optional.
    return find_member(members, name)
        .and_then([](const Member& m) { return m.email; })
        .and_then(domain_of);
}

inline int points_after_bonus(const std::vector<Member>& members, const std::string& name) {
    // The bonus must be added inside the chain. `value_or(0) + 10` would give
    // strangers 10 points.
    return find_member(members, name)
        .transform([](const Member& m) { return m.points + 10; })
        .value_or(0);
}
