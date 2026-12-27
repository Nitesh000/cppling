// sqlite_open: solution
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
        int code = sqlite3_open(path.c_str(), &db_);
        if (code == SQLITE_OK) return;
        // If a constructor throws, the destructor doesn't run. So we close here. And we copy the
        // message first: it belongs to the connection and is gone after closing.
        std::string message = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        throw SqlError(code, message);
    }

    // Declaring a move operation removes the copy operations.
    Database(Database&& other) noexcept : db_(std::exchange(other.db_, nullptr)) {}
    Database& operator=(Database&& other) noexcept {
        // `other` gets our old connection and closes it when it dies.
        std::swap(db_, other.db_);
        return *this;
    }
    ~Database() { sqlite3_close(db_); }  // closing nullptr is allowed

    void exec(const std::string& sql) {
        // The last parameter could give us the message, but then we would have to free it with
        // sqlite3_free. sqlite3_errmsg tells the same and needs no cleaning up.
        int code = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, nullptr);
        if (code != SQLITE_OK) throw SqlError(code, sqlite3_errmsg(db_));
    }

    std::int64_t last_id() const { return sqlite3_last_insert_rowid(db_); }

    sqlite3* get() const { return db_; }

private:
    sqlite3* db_ = nullptr;
};

// The short way: std::unique_ptr<sqlite3, Closer> as the member. Then you write neither a
// destructor nor move operations (the rule of zero).
