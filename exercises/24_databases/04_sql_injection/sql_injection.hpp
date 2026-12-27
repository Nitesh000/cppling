// sql_injection: Bug hunt: the open back door
//
// Type  ' OR '1'='1  as the password, and you are logged in as anybody. The text of the user
// becomes a part of the SQL:
//
//     ... WHERE name = 'ada' AND password = '' OR '1'='1'
//                                            '---------' written by the attacker
//
// This has been known since 1998 and is still among the most common security holes. Removing
// quotes from the input is no cure, there is always another trick. The cure: SQL and values travel
// separately, as in the previous exercises.
//
//     Statement s(db, "SELECT name FROM users WHERE age > ?");
//     s.bind(18);                      // sets all gaps in order: bind(18, "x", ...)
//                                      // or from a std::vector: s.bind_all(values)
//     while (s.step()) use(s.text(0));
//
// A `?` can stand only for a *value*, never for a name of a column or a word like DESC. For those,
// choose between texts that you wrote yourself.
//
// YOUR TASK: close all the holes. For normal input nothing changes. Note the comments.
//
// Check it:  ./cppling check sql_injection
// Stuck?     ./cppling hint sql_injection
#pragma once

#include <string>
#include <vector>

#include "db.hpp"

// Are name and password right? (Real passwords must be stored as hashes, of course.)
inline bool login(Database& db, const std::string& name, const std::string& password) {
    Statement s(db, "SELECT count(*) FROM users WHERE name = '" + name + "' AND password = '" + password + "'");
    s.step();
    return s.integer(0) > 0;
}

// The names that contain `term`, sorted by the column `sort_by`: "name" or "age". Anything else means
// "name". In LIKE, % and _ are wildcards. If the user types one, it has to be found literally.
inline std::vector<std::string> search(Database& db, const std::string& term, const std::string& sort_by) {
    Statement s(db, "SELECT name FROM users WHERE name LIKE '%" + term + "%' ORDER BY " + sort_by);
    std::vector<std::string> names;
    while (s.step()) names.push_back(s.text(0));
    return names;
}

// Changes the password of one user.
inline void change_password(Database& db, const std::string& name, const std::string& password) {
    db.exec("UPDATE users SET password = '" + password + "' WHERE name = '" + name + "'");
}

// The ages of these users, sorted. An empty list of names gives an empty result.
inline std::vector<int> ages(Database& db, const std::vector<std::string>& names) {
    std::string list;
    for (const auto& n : names) list += (list.empty() ? "'" : ", '") + n + "'";
    Statement s(db, "SELECT age FROM users WHERE name IN (" + list + ") ORDER BY age");
    std::vector<int> result;
    while (s.step()) result.push_back(static_cast<int>(s.integer(0)));
    return result;
}
