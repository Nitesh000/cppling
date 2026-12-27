// cycle_hunt: solution

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class Team;

class Employee {
public:
    explicit Employee(std::string name) : name_(std::move(name)) { ++alive; }
    ~Employee() { --alive; }
    Employee(const Employee&) = delete;
    Employee& operator=(const Employee&) = delete;

    const std::string& name() const { return name_; }
    std::string team_name() const;

    static inline int alive = 0;  // for the tests

private:
    friend void join(const std::shared_ptr<Employee>& who, const std::shared_ptr<Team>& team);

    std::string name_;
    // The way back only observes. Rule of thumb for trees and parent-child
    // structures: owning pointers go down, weak or raw pointers go up.
    std::weak_ptr<Team> team_;
};

class Team {
public:
    explicit Team(std::string name) : name_(std::move(name)) { ++alive; }
    ~Team() { --alive; }
    Team(const Team&) = delete;
    Team& operator=(const Team&) = delete;

    const std::string& name() const { return name_; }
    std::size_t size() const { return members_.size(); }

    static inline int alive = 0;  // for the tests

private:
    friend void join(const std::shared_ptr<Employee>& who, const std::shared_ptr<Team>& team);

    std::string name_;
    std::vector<std::shared_ptr<Employee>> members_;
};

// Makes an employee a member of the team, and lets them know about it. Somebody
// who changes teams leaves the old one.
inline void join(const std::shared_ptr<Employee>& who, const std::shared_ptr<Team>& team) {
    // lock() gives a shared_ptr or an empty one, in a single step. Asking
    // expired() first and locking later would leave a gap in which another
    // thread could delete the team.
    if (auto old = who->team_.lock()) std::erase(old->members_, who);
    team->members_.push_back(who);
    who->team_ = team;
}

inline std::string Employee::team_name() const {
    const auto team = team_.lock();
    return team ? team->name() : "no team";
}

// A raw `Team*` would also break the cycle. It is fine when the parent always
// outlives the child. Here an employee may outlive the team, and a raw pointer
// would dangle without any way to notice.
//
// How do people find such leaks? With LeakSanitizer, as here, or with a counter
// like `alive` in tests. The leak grows slowly, so in production you only see
// memory use that never goes down.
