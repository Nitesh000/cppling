// sqlite_open: A database in one file
//
// A database keeps data safe, also when the power fails, and finds it fast. Most are servers.
// SQLite is a library: the whole database is one file (or lives in memory, with the name
// ":memory:"). It is in every phone and every browser, and its SQL is close to that of the
// big ones.
//
// It is written in C. So nobody cleans up for you, and errors are numbers:
//
//     sqlite3* db = nullptr;
//     int code = sqlite3_open("notes.db", &db);       // SQLITE_OK is 0
//     const char* why = sqlite3_errmsg(db);            // the last error as text
//     sqlite3_close(db);                               // also needed if opening FAILED
//
//     sqlite3_exec(db, "CREATE TABLE ...; INSERT ...", nullptr, nullptr, nullptr);
//
// Exactly the job for RAII and exceptions: one small class, and the rest of the program
// can forget these rules.
//
// YOUR TASK: complete the class Database.
//
// * The constructor opens the file, or throws an SqlError with SQLite's code and message.
//   Nothing may leak, not even then.
// * The destructor closes. A Database can be moved, but not copied.
// * `exec` runs SQL, or throws an SqlError.
//
// Check it:  ./cppling check sqlite_open
// Stuck?     ./cppling hint sqlite_open
#pragma once

#include <sqlite3.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

class SqlError : public std::runtime_error {
public:
    SqlError(int code, const std::string& message) : std::runtime_error(message), code_(code) {}
    int code() const { return code_; }

private:
    int code_;
};

class Database {
public:
    explicit Database(const std::string& path) {
        // TODO
        (void)path;
    }

    // TODO: closing, moving, no copying

    void exec(const std::string& sql) {
        // TODO
        (void)sql;
    }

    // The id of the last row that was inserted (sqlite3_last_insert_rowid).
    std::int64_t last_id() const {
        // TODO
        return 0;
    }

    sqlite3* get() const { return db_; }

private:
    sqlite3* db_ = nullptr;
};
