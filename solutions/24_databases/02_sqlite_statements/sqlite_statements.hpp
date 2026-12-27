// sqlite_statements: solution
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
        // With a length, because a string_view has no '\0' at its end. If this fails, statement_
        // is still nullptr and there is nothing to clean up.
        check(sqlite3_prepare_v2(db.get(), sql.data(), static_cast<int>(sql.size()), &statement_, nullptr), db.get());
    }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    ~Statement() { sqlite3_finalize(statement_); }

    void bind(int index, std::int64_t value) { check(sqlite3_bind_int64(statement_, index, value), db()); }
    void bind(int index, std::optional<std::string_view> value) {
        if (!value) return check(sqlite3_bind_null(statement_, index), db());
        // An empty string_view may have the data nullptr, and SQLite takes that for NULL.
        const char* data = value->empty() ? "" : value->data();
        // TRANSIENT: SQLite makes its own copy. SQLITE_STATIC would save it, but then the text
        // has to live until the statement has run. Rarely worth the danger.
        check(sqlite3_bind_text(statement_, index, data, static_cast<int>(value->size()), SQLITE_TRANSIENT), db());
    }

    bool step() {
        int code = sqlite3_step(statement_);
        if (code == SQLITE_ROW) return true;
        if (code == SQLITE_DONE) return false;
        throw SqlError(code, sqlite3_errmsg(db()));
    }

    // Its result repeats the error of the last step, which was reported already.
    void reset() { sqlite3_reset(statement_); }

    std::int64_t integer(int column) const { return sqlite3_column_int64(statement_, column); }
    std::optional<std::string> text(int column) const {
        // For NULL, column_text returns nullptr. A std::string is a copy, so nobody has to know
        // that the pointer dies with the next step.
        auto data = reinterpret_cast<const char*>(sqlite3_column_text(statement_, column));
        if (!data) return std::nullopt;
        return std::string(data, static_cast<std::size_t>(sqlite3_column_bytes(statement_, column)));
    }

private:
    // Every statement knows its database.
    sqlite3* db() const { return sqlite3_db_handle(statement_); }
    static void check(int code, sqlite3* db) {
        if (code != SQLITE_OK) throw SqlError(code, sqlite3_errmsg(db));
    }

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
    Statement s(db, "INSERT INTO books (title, year, author) VALUES (?, ?, ?)");
    for (const auto& book : books) {
        s.bind(1, book.title);
        s.bind(2, book.year);
        s.bind(3, book.author);
        s.step();
        s.reset();
    }
    // With a transaction around the loop this would be about a hundred times faster on a real
    // disk. Soon!
}

// All books from this year on, ordered by year, then by title.
inline std::vector<Book> books_since(Database& db, std::int64_t year) {
    // Name the columns. With SELECT *, a new column in the table changes the numbers below.
    Statement s(db, "SELECT title, year, author FROM books WHERE year >= ? ORDER BY year, title");
    s.bind(1, year);
    std::vector<Book> books;
    while (s.step()) books.push_back({s.text(0).value_or(""), s.integer(1), s.text(2)});
    return books;
}
