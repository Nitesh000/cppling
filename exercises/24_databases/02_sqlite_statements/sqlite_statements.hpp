// sqlite_statements: Questions with gaps
//
// A *prepared statement* is SQL that the database has already understood, with a `?` for each
// value. You fill in the values, run it, and can do so again and again. That is fast, and it is
// safe: a value never gets mixed up with the SQL around it.
//
//     sqlite3_prepare_v2(db, "SELECT name FROM users WHERE age > ?", -1, &statement, nullptr);
//     sqlite3_bind_int64(statement, 1, 18);              // the gaps count from 1 ...
//     while (sqlite3_step(statement) == SQLITE_ROW)      // one row per call, then SQLITE_DONE
//         sqlite3_column_text(statement, 0);             // ... but the columns from 0!
//     sqlite3_reset(statement);                          // ready to run once more
//     sqlite3_finalize(statement);                       // throw it away
//
// For text there are sqlite3_bind_text(statement, i, data, bytes, SQLITE_TRANSIENT), which makes
// a copy, and sqlite3_column_bytes for the length. The pointer from sqlite3_column_text is valid
// only until the next step. NULL has its own functions: sqlite3_bind_null, and
// sqlite3_column_type(statement, i) == SQLITE_NULL.
//
// YOUR TASK: complete the class Statement. All errors become an SqlError. Then use it for the
// two functions at the end.
//
// Check it:  ./cppling check sqlite_statements
// Stuck?     ./cppling hint sqlite_statements
#pragma once

#include <sqlite3.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "database.hpp"  // Database (exec, get) and SqlError

class Statement {
public:
    Statement(Database& db, std::string_view sql) {
        // TODO
        (void)db;
        (void)sql;
    }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    ~Statement() {
        // TODO
    }

    // Fills gap number `index`, counted from 1. std::nullopt becomes NULL.
    void bind(int index, std::int64_t value) {
        // TODO
        (void)index;
        (void)value;
    }
    void bind(int index, std::optional<std::string_view> value) {
        // TODO
        (void)index;
        (void)value;
    }

    // Goes to the next row. False if there is none.
    bool step() {
        // TODO
        return false;
    }

    // Makes it ready to run again. The values stay in the gaps.
    void reset() {
        // TODO
    }

    // The columns of the current row, counted from 0.
    std::int64_t integer(int column) const {
        // TODO
        (void)column;
        return 0;
    }
    std::optional<std::string> text(int column) const {  // std::nullopt for NULL
        // TODO
        (void)column;
        return std::nullopt;
    }

private:
    sqlite3_stmt* statement_ = nullptr;
};

struct Book {
    std::string title;
    std::int64_t year = 0;
    std::optional<std::string> author;  // some are unknown
    bool operator==(const Book&) const = default;
};

// The table: books (title TEXT NOT NULL, year INTEGER NOT NULL, author TEXT)
// Prepares one statement and uses it for all of the books.
inline void add_books(Database& db, const std::vector<Book>& books) {
    // TODO
    (void)db;
    (void)books;
}

// All books from this year on, ordered by year, then by title.
inline std::vector<Book> books_since(Database& db, std::int64_t year) {
    // TODO
    (void)db;
    (void)year;
    return {};
}
