// sql_injection: solution
#pragma once

#include <string>
#include <vector>

#include "db.hpp"

inline bool login(Database& db, const std::string& name, const std::string& password) {
    // The database has understood the SQL before it sees the values. Whatever they contain, they
    // cannot change its meaning any more.
    Statement s(db, "SELECT count(*) FROM users WHERE name = ? AND password = ?");
    s.bind(name, password);
    s.step();
    return s.integer(0) > 0;
}

inline std::vector<std::string> search(Database& db, const std::string& term, const std::string& sort_by) {
    // Wildcards are a different problem: no injection, but wrong results (and slow ones). So we put
    // a \ in front of them and tell LIKE about it.
    std::string pattern = "%";
    for (char c : term) {
        if (c == '%' || c == '_' || c == '\\') pattern += '\\';
        pattern += c;
    }
    pattern += '%';
    // The user's text only *chooses* between two texts of ours. It never gets into the SQL.
    const std::string order = sort_by == "age" ? "age" : "name";
    Statement s(db, "SELECT name FROM users WHERE name LIKE ? ESCAPE '\\' ORDER BY " + order);
    s.bind(pattern);
    std::vector<std::string> names;
    while (s.step()) names.push_back(s.text(0));
    return names;
}

inline void change_password(Database& db, const std::string& name, const std::string& password) {
    Statement s(db, "UPDATE users SET password = ? WHERE name = ?");
    s.bind(password, name);
    s.run();
}

inline std::vector<int> ages(Database& db, const std::vector<std::string>& names) {
    // Run a small statement once per name? That works, but it is slow with a database server. One
    // JSON text as the value of one gap would be another good way:
    // name IN (SELECT value FROM json_each(?)). Here we build as many question marks as we need:
    // the SQL contains no user text, only their number.
    if (names.empty()) return {};
    std::string gaps;
    for (std::size_t i = 0; i < names.size(); ++i) gaps += i == 0 ? "?" : ", ?";
    Statement s(db, "SELECT age FROM users WHERE name IN (" + gaps + ") ORDER BY age");
    s.bind_all(names);
    std::vector<int> result;
    while (s.step()) result.push_back(static_cast<int>(s.integer(0)));
    return result;
}
