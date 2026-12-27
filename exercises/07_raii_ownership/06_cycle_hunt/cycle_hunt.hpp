// cycle_hunt: Bug hunt: they hold each other
//
// shared_ptr deletes an object when its last owner goes. Now think of two
// objects that own each other. Everybody else lets go, but each of them is
// still kept alive by the other one, forever. That is a memory leak, and it is
// the classic bug with shared_ptr:
//
//     ┌──────┐ ──owns──► ┌──────────┐
//     │ Team │           │ Employee │      nobody else needs them,
//     └──────┘ ◄──owns── └──────────┘      but both counters are 1
//
// The cure is std::weak_ptr: it knows the object, but doesn't own it. Before
// using it you ask for a real shared_ptr with lock(), which is empty if the
// object is already gone:
//
//     std::weak_ptr<Cat> maybe = cat;          // the counter doesn't change
//     if (auto c = maybe.lock()) c->purr();    // safe: c is an owner for now
//
// YOUR TASK: the tests say that teams and employees are never deleted. Find
// out who should own whom, and break the cycle.
//   - A team keeps its members alive, but no employee keeps a team alive.
//   - team_name() returns "no team" if there is no team, or if it is gone.
//
// Check it:  ./cppling check cycle_hunt
// Stuck?     ./cppling hint cycle_hunt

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
    std::shared_ptr<Team> team_;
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
    if (who->team_) std::erase(who->team_->members_, who);
    team->members_.push_back(who);
    who->team_ = team;
}

inline std::string Employee::team_name() const {
    return team_ ? team_->name() : "no team";
}
