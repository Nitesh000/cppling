// module_boundaries: The guard at the module border
//
// A MODULAR MONOLITH is one program, one build, one deployment, but with clear
// walls inside. For most teams it is a better start than twenty microservices.
// The walls only survive if a machine guards them. One `#include` in a hurry is
// enough, and a year later everything depends on everything.
//
//     modules/orders/api.hpp              others may include this
//     modules/orders/internal/tax.hpp     only orders itself may include this
//
// Large companies have such a check in their build (Bazel calls it "visibility").
// You will write a small one. It gets the rules and the files as text:
//
//     orders: payments shared        orders may use payments and shared
//     payments: shared
//     shared:
//
// YOUR TASK: write two functions.
//
// check_includes(rules, files) looks at every line of the form
//     #include "modules/<module>/<rest>"
// in every file whose path is modules/<module>/<rest>. Spaces are allowed before
// and after the '#' and before the quote. Everything else is ignored: other
// lines, <system headers>, other paths. A module may always include itself. The
// problems, sorted by file and then by line number:
//     modules/orders/a.cpp:3: orders must not use billing
//     modules/orders/a.cpp:4: internal/tax.hpp is private to payments
// If both are true for a line, only the first message is reported.
//
// find_cycle(rules) returns a circle in the allowed dependencies, for example
// {"a", "b", "c", "a"}, or an empty list. In a circle no part can be understood,
// tested or replaced alone. The circle starts with its alphabetically smallest
// module. If there are several circles, any of them is fine.
//
// Check it:  ./cppling check module_boundaries
// Stuck?     ./cppling hint module_boundaries

#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

using Rules = std::map<std::string, std::set<std::string>>;
using Files = std::map<std::string, std::string>;  // path -> content

inline std::vector<std::string> check_includes(const Rules& rules, const Files& files) {
    // TODO
    return {};
}

inline std::vector<std::string> find_cycle(const Rules& rules) {
    // TODO
    return {"?"};
}
