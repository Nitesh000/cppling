// The small SQLite wrapper from the first two exercises. You don't edit this file.
#pragma once

#include <sqlite3.h>

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

class SqlError : public std::runtime_error {
public:
    SqlError(int code, const std::string& message) : std::runtime_error(message), code_(code) {}
    int code() const { return code_; }  // SQLITE_CONSTRAINT, SQLITE_BUSY, ...

private:
    int code_;
};

class Database {
public:
    explicit Database(const std::string& path) {
        int code = sqlite3_open(path.c_str(), &db_);
        if (code != SQLITE_OK) {
            std::string message = sqlite3_errmsg(db_);
            sqlite3_close(db_);
            throw SqlError(code, message);
        }
        sqlite3_busy_timeout(db_, 3000);
    }
    Database(Database&& other) noexcept : db_(std::exchange(other.db_, nullptr)) {}
    Database& operator=(Database&& other) noexcept {
        std::swap(db_, other.db_);
        return *this;
    }
    ~Database() { sqlite3_close(db_); }

    // Runs one or more statements without results.
    void exec(const std::string& sql) {
        if (int code = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, nullptr); code != SQLITE_OK) throw SqlError(code, sqlite3_errmsg(db_));
    }
    std::int64_t last_id() const { return sqlite3_last_insert_rowid(db_); }
    int changes() const { return sqlite3_changes(db_); }  // rows changed by the last statement
    sqlite3* get() const { return db_; }

private:
    sqlite3* db_ = nullptr;
};

// Statement s(db, "SELECT name FROM users WHERE age > ?");
// s.bind(18);
// while (s.step()) use(s.text(0));
class Statement {
public:
    Statement(Database& db, std::string_view sql) {
        if (int code = sqlite3_prepare_v2(db.get(), sql.data(), static_cast<int>(sql.size()), &statement_, nullptr); code != SQLITE_OK)
            throw SqlError(code, sqlite3_errmsg(db.get()));
    }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    ~Statement() { sqlite3_finalize(statement_); }

    // Sets all the ? in order.
    template <class... Values>
    Statement& bind(const Values&... values) {
        sqlite3_reset(statement_);
        int index = 0;
        (set(++index, values), ...);
        return *this;
    }

    // The same for a list whose length is known only at run time.
    template <class List>
    Statement& bind_all(const List& values) {
        sqlite3_reset(statement_);
        int index = 0;
        for (const auto& v : values) set(++index, v);
        return *this;
    }

    // Moves on to the next row. False: there are no more.
    bool step() {
        int code = sqlite3_step(statement_);
        if (code == SQLITE_ROW) return true;
        if (code == SQLITE_DONE) return false;
        std::string message = sqlite3_errmsg(sqlite3_db_handle(statement_));
        sqlite3_reset(statement_);
        throw SqlError(code, message);
    }
    // For INSERT, UPDATE and DELETE.
    void run() {
        while (step()) {
        }
        sqlite3_reset(statement_);
    }

    // The columns of the current row, counted from 0.
    std::int64_t integer(int column) const { return sqlite3_column_int64(statement_, column); }
    double real(int column) const { return sqlite3_column_double(statement_, column); }
    std::string text(int column) const {
        auto p = reinterpret_cast<const char*>(sqlite3_column_text(statement_, column));
        return p ? std::string(p, static_cast<std::size_t>(sqlite3_column_bytes(statement_, column))) : std::string();
    }
    bool is_null(int column) const { return sqlite3_column_type(statement_, column) == SQLITE_NULL; }

private:
    void set(int i, std::int64_t v) { check(sqlite3_bind_int64(statement_, i, v)); }
    void set(int i, int v) { check(sqlite3_bind_int64(statement_, i, v)); }
    void set(int i, double v) { check(sqlite3_bind_double(statement_, i, v)); }
    void set(int i, std::nullptr_t) { check(sqlite3_bind_null(statement_, i)); }
    void set(int i, std::string_view v) { check(sqlite3_bind_text(statement_, i, v.empty() ? "" : v.data(), static_cast<int>(v.size()), SQLITE_TRANSIENT)); }
    void set(int i, const std::string& v) { set(i, std::string_view(v)); }
    void set(int i, const char* v) { set(i, std::string_view(v)); }
    void check(int code) {
        if (code != SQLITE_OK) throw SqlError(code, sqlite3_errmsg(sqlite3_db_handle(statement_)));
    }
    sqlite3_stmt* statement_ = nullptr;
};
