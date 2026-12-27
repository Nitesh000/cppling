// sqlite_pool: Connections to borrow
//
// Opening a connection is slow: with a database server it takes several journeys through the network. But
// one connection for all threads is no good either, because a transaction belongs to the connection. The
// COMMIT of one thread would also commit the half-finished work of another!
//
// So servers keep a *pool*: a few open connections. A thread borrows one, uses it alone, gives it back.
//
//     thread 1  ---- acquire() ---->  [ A* | B  | C  ]      * = lent out
//     thread 2  ---- acquire() ---->  [ A* | B* | C  ]
//     all lent out?  wait until somebody gives one back, but not forever
//
// Giving back must not be forgotten, also not when an exception flies by. You know who takes care of that:
// a destructor. `acquire` returns a *lease*, which gives its connection back when it dies.
//
// Waiting is the job of a std::condition_variable:
//
//     std::unique_lock lock(mutex_);
//     if (!cv_.wait_for(lock, limit, [&] { return !items_.empty(); })) ...   // too late
//
// YOUR TASK: write the pool.
//
// * It calls `open` only when a connection is needed and none is free, `size` times at most, and never while
//   it holds the mutex: opening is slow. If `open` throws, the exception goes to the caller of `acquire`, and the
//   place is free again.
// * If all are lent out, `acquire` waits up to `limit`, then throws a PoolTimeout.
// * A connection that comes back with an open transaction must be rolled back first: the next one shall not
//   inherit it. (sqlite3_get_autocommit(db.get()) is 0 inside of a transaction.)
// * A lease can be moved. It gives back exactly once. All leases die before the pool.
//
// Check it:  ./cppling check sqlite_pool
// Stuck?     ./cppling hint sqlite_pool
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
        // TODO: moving, giving back

        Database& operator*() const { return *db_; }
        Database* operator->() const { return db_.get(); }

    private:
        Pool* pool_;
        std::unique_ptr<Database> db_;
    };

    Pool(std::size_t size, std::function<Database()> open) : size_(size), open_(std::move(open)) {}

    Lease acquire(std::chrono::milliseconds limit) {
        // TODO
        (void)limit;
        return Lease(this, std::make_unique<Database>(open_()));
    }

private:
    std::size_t size_;
    std::function<Database()> open_;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::vector<std::unique_ptr<Database>> free_;
};
