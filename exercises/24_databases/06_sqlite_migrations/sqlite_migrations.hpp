// sqlite_migrations: The table that grows with the program
//
// Version 2 of your program needs a new column. But a thousand users already have a database with the
// old tables, full of data. *Migrations* solve that: a numbered list of small steps that is only ever
// extended, never changed.
//
//     1  CREATE TABLE users (name TEXT)
//     2  ALTER TABLE users ADD COLUMN email TEXT
//     3  CREATE INDEX ...
//
// The database remembers how far it is. At each start the program runs what is missing. A new database
// runs all steps, an old one only the last few, and both end up the same. Tools such as Flyway or
// Liquibase do this for big systems.
//
// SQLite has a place for the number: `PRAGMA user_version` reads it (0 in a new database), and
// `PRAGMA user_version = 3` writes it. A PRAGMA takes no `?`. The value takes part in transactions.
//
// YOUR TASK: write both functions. `migrate`
//
// * runs the missing migrations in order, each in its own transaction together with the new number;
// * returns how many it ran;
// * if one fails, throws a MigrationError with its version and its name in the text. Then the steps
//   before it stay, and nothing of the failed one is left;
// * throws a std::runtime_error if the database is *newer* than the program, and changes nothing;
// * throws a std::invalid_argument if the versions in the list aren't 1, 2, 3, ..., before it does anything.
//
// Check it:  ./cppling check sqlite_migrations
// Stuck?     ./cppling hint sqlite_migrations
#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include "db.hpp"

struct Migration {
    int version = 0;
    std::string name;
    std::string sql;  // may contain several statements
};

class MigrationError : public std::runtime_error {
public:
    MigrationError(int version, const std::string& message) : std::runtime_error(message), version_(version) {}
    int version() const { return version_; }

private:
    int version_;
};

// How far is this database?
inline int schema_version(Database& db) {
    // TODO
    (void)db;
    return -1;
}

inline int migrate(Database& db, const std::vector<Migration>& migrations) {
    // TODO
    (void)db;
    (void)migrations;
    return 0;
}
