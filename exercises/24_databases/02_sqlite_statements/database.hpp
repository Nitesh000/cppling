// The class from the previous exercise. You don't edit this file.
#pragma once

#include <sqlite3.h>

#include <stdexcept>
#include <string>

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
        std::string message = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        throw SqlError(code, message);
    }
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    ~Database() { sqlite3_close(db_); }
    void exec(const std::string& sql) {
        if (int code = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, nullptr); code != SQLITE_OK) throw SqlError(code, sqlite3_errmsg(db_));
    }
    sqlite3* get() const { return db_; }

private:
    sqlite3* db_ = nullptr;
};
