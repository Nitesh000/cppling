// sqlite_migrations: solution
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

inline int schema_version(Database& db) {
    Statement s(db, "PRAGMA user_version");
    s.step();
    return static_cast<int>(s.integer(0));
}

inline int migrate(Database& db, const std::vector<Migration>& migrations) {
    // Two developers who both add "number 7" on their branches: that happens every week. Notice it
    // here, before the first user does.
    for (std::size_t i = 0; i < migrations.size(); ++i)
        if (migrations[i].version != static_cast<int>(i) + 1) throw std::invalid_argument("migrations must be numbered 1, 2, 3, ...");

    const int current = schema_version(db);
    // Somebody started an old program with a new database. Writing now could damage it. An empty
    // list means a program without migrations.
    if (!migrations.empty() && current > migrations.back().version) throw std::runtime_error("the database is newer than this program");

    int count = 0;
    for (const auto& m : migrations) {
        if (m.version <= current) continue;
        try {
            db.exec("BEGIN IMMEDIATE");
            db.exec(m.sql);
            // Part of the same transaction: step and number can never disagree. Putting the number
            // into the text is safe, it is an int and not a text from outside.
            db.exec("PRAGMA user_version = " + std::to_string(m.version));
            db.exec("COMMIT");
        } catch (const SqlError& e) {
            // No exception here, please: we are already reporting one.
            sqlite3_exec(db.get(), "ROLLBACK", nullptr, nullptr, nullptr);
            throw MigrationError(m.version, "migration " + std::to_string(m.version) + " (" + m.name + "): " + e.what());
        }
        ++count;
    }
    return count;
}

// SQLite and PostgreSQL can roll back a CREATE TABLE. MySQL cannot, so there each migration should
// contain only one statement. And when several servers start at once, only one may migrate: read the
// version again inside of the transaction, or use a lock.
