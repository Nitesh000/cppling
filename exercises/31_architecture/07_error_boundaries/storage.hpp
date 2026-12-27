// The storage layer. Not part of the task.
#pragma once

#include <map>
#include <optional>
#include <stdexcept>
#include <string>

// Thrown when the database itself has a problem.
struct DatabaseError : std::runtime_error {
    bool temporary;  // true: it may work if you try again later
    DatabaseError(const std::string& what, bool t) : std::runtime_error(what), temporary(t) {}
};

struct Accounts {
    std::map<std::string, long> balance;  // cents
    std::optional<DatabaseError> broken;  // set by the tests
    int writes = 0;

    std::optional<long> load(const std::string& id) const {
        if (broken) throw *broken;
        auto it = balance.find(id);
        if (it == balance.end()) return std::nullopt;
        return it->second;
    }
    void store(const std::string& id, long value) {
        if (broken) throw *broken;
        ++writes;
        balance[id] = value;
    }
};
