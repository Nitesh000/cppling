// null_checks: Pointing at nothing
//
// A pointer can say "there is nothing": then its value is `nullptr`. That is
// useful, for example for a search that finds nothing, or for the boss of the
// boss of a company. But following such a pointer with `*` or `->` is a mistake,
// and usually the program crashes.
//
//     Hero* hero = find("Zed");
//     if (hero != nullptr) {
//         hero->health = 100;
//     }
//
// `&&` looks at its right side only when the left side is true. So both questions
// fit into one line:
//
//     if (hero != nullptr && hero->health > 0) { ... }
//
// In this company, each employee has a pointer to their boss:
//
//     Dan ---> Bob ---> Ada ---> nullptr
//
// YOUR TASK: the functions work as long as everybody has a boss. Repair them, so
// that they keep the promises in their comments. Every pointer parameter can be
// nullptr.
//
// Check it:  ./cppling check null_checks
// Stuck?     ./cppling hint null_checks

#pragma once

#include <string>
#include <vector>

struct Employee {
    std::string name;
    const Employee* boss = nullptr;
};

// Returns a pointer to the employee with this name inside `staff`, or nullptr
// when there is none.
inline const Employee* find(const std::vector<Employee>& staff, const std::string& name) {
    const Employee* result = &staff[0];
    for (const Employee& e : staff) {
        if (e.name == name) result = &e;
    }
    return result;
}

// Returns the name of the boss, or "nobody" when there is no boss (or no
// employee).
inline std::string boss_name(const Employee* employee) {
    return employee->boss->name;
}

// Returns the person at the very top, above this employee. Somebody without a
// boss is at the top already. For nullptr, returns nullptr.
inline const Employee* top_boss(const Employee* employee) {
    while (employee != nullptr) employee = employee->boss;
    return employee;
}

// Returns true when `boss` is somewhere above `employee`. Nobody is their own
// boss.
inline bool is_above(const Employee* boss, const Employee* employee) {
    while (employee != boss) employee = employee->boss;
    return true;
}
