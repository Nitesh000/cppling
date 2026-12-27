// null_checks: solution

#pragma once

#include <string>
#include <vector>

struct Employee {
    std::string name;
    const Employee* boss = nullptr;
};

inline const Employee* find(const std::vector<Employee>& staff, const std::string& name) {
    // Return as soon as we know the answer. Reaching the end means: not found.
    for (const Employee& e : staff) {
        if (e.name == name) return &e;  // const& matters: a copy would die here
    }
    return nullptr;
}

inline std::string boss_name(const Employee* employee) {
    // Two arrows need two checks, from left to right.
    if (employee == nullptr || employee->boss == nullptr) return "nobody";
    return employee->boss->name;
}

inline const Employee* top_boss(const Employee* employee) {
    if (employee == nullptr) return nullptr;
    // Ask whether there IS a next one before stepping there. The old loop took
    // one step too many and always ended at nullptr.
    while (employee->boss != nullptr) employee = employee->boss;
    return employee;
}

inline bool is_above(const Employee* boss, const Employee* employee) {
    if (boss == nullptr || employee == nullptr) return false;
    // Start one level up, because nobody is their own boss. A for loop suits a
    // chain of pointers well: start, "is there one?", go to the next.
    for (const Employee* e = employee->boss; e != nullptr; e = e->boss) {
        if (e == boss) return true;
    }
    return false;
}

// `if (employee)` is short for `if (employee != nullptr)`, and `if (!employee)`
// for the opposite. Both styles are common, so follow your team.
// When nullptr makes no sense for a function, take a reference instead. Then the
// question never comes up.
