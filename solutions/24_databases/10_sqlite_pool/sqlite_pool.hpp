// sqlite_pool: solution
#pragma once

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <utility>
#include <vector>

#include "db.hpp"

struct PoolTimeout : std::runtime_error {
    PoolTimeout() : std::runtime_error("no database connection was free in time") {}
};

class Pool {
public:
    class Lease {
    public:
        Lease(Pool* pool, std::unique_ptr<Database> db) : pool_(pool), db_(std::move(db)) {}
        // The unique_ptr is empty after a move, and that is how the destructor knows that there is
        // nothing to give back.
        Lease(Lease&&) noexcept = default;
        Lease& operator=(Lease&& other) noexcept {
            // `other` takes over our old connection, and gives it back when it dies.
            std::swap(pool_, other.pool_);
            std::swap(db_, other.db_);
            return *this;
        }
        ~Lease() {
            if (db_) pool_->give_back(std::move(db_));
        }

        Database& operator*() const { return *db_; }
        Database* operator->() const { return db_.get(); }

    private:
        Pool* pool_;
        std::unique_ptr<Database> db_;
    };

    Pool(std::size_t size, std::function<Database()> open) : size_(size), open_(std::move(open)) { free_.reserve(size); }

    Lease acquire(std::chrono::milliseconds limit) {
        {
            std::unique_lock lock(mutex_);
            // The version with a condition handles wake-ups without a reason, and keeps the limit.
            if (!cv_.wait_for(lock, limit, [&] { return !free_.empty() || open_count_ < size_; })) throw PoolTimeout();
            if (!free_.empty()) {
                // From the back: the one used last is still warm in all the caches.
                auto db = std::move(free_.back());
                free_.pop_back();
                return Lease(this, std::move(db));
            }
            // Reserve the place while we hold the lock. Then nobody else opens too many.
            ++open_count_;
        }
        // Without the lock: opening may take a second, and the others want to give back.
        try {
            return Lease(this, std::make_unique<Database>(open_()));
        } catch (...) {
            {
                std::scoped_lock lock(mutex_);
                --open_count_;
            }
            cv_.notify_one();  // somebody who waits may try now
            throw;
        }
    }

private:
    // Called by a destructor, so it must not throw. free_ has room for all (see the constructor).
    void give_back(std::unique_ptr<Database> db) noexcept {
        if (sqlite3_get_autocommit(db->get()) == 0) sqlite3_exec(db->get(), "ROLLBACK", nullptr, nullptr, nullptr);
        {
            std::scoped_lock lock(mutex_);
            free_.push_back(std::move(db));
        }
        cv_.notify_one();
    }

    std::size_t size_;
    std::function<Database()> open_;
    std::mutex mutex_;
    std::size_t open_count_ = 0;  // lent out, free, or just being opened
    std::condition_variable cv_;
    std::vector<std::unique_ptr<Database>> free_;
};

// Real pools also check whether a connection that was idle for long still works, and they close
// connections after some time. How large? Smaller than people think: often twice the number of the
// database's processor cores. With more, they only wait for each other inside of the database.
