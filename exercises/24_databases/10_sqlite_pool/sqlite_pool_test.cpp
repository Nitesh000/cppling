#include "sqlite_pool.hpp"

#include <doctest/doctest.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <future>
#include <latch>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {
using namespace std::chrono_literals;
namespace fs = std::filesystem;

struct Counting {
    std::atomic<int> opened = 0;
    std::function<Database()> open() {
        return [this] {
            ++opened;
            return Database(":memory:");
        };
    }
};
}  // namespace

TEST_CASE("connections are opened when needed, and used again") {
    Counting c;
    Pool pool(3, c.open());
    CHECK_MESSAGE(c.opened.load() == 0, "nobody needed a connection yet");
    for (int i = 0; i < 5; ++i) {
        auto db = pool.acquire(1s);
        db->exec("SELECT 1");
    }
    CHECK_MESSAGE(c.opened.load() == 1, "one after the other: one connection is enough, but " << c.opened.load() << " were opened");
    auto a = pool.acquire(1s);
    auto b = pool.acquire(1s);
    CHECK(&*a != &*b);
    CHECK(c.opened.load() == 2);
}

TEST_CASE("when all are lent out, acquire gives up after the limit") {
    Counting c;
    Pool pool(2, c.open());
    auto a = pool.acquire(1s);
    std::optional b = pool.acquire(1s);
    auto start = std::chrono::steady_clock::now();
    CHECK_THROWS_AS(pool.acquire(50ms), PoolTimeout);
    CHECK(std::chrono::steady_clock::now() - start >= 45ms);
    b.reset();
    CHECK_NOTHROW(pool.acquire(50ms));
    CHECK(c.opened.load() == 2);
}

TEST_CASE("a waiting thread gets the connection that comes back") {
    Counting c;
    Pool pool(1, c.open());
    std::optional first = pool.acquire(1s);
    auto other = std::async(std::launch::async, [&] {
        try {
            auto db = pool.acquire(10s);
            return true;
        } catch (const PoolTimeout&) {
            return false;
        }
    });
    CHECK(other.wait_for(50ms) == std::future_status::timeout);
    first.reset();
    CHECK_MESSAGE(other.wait_for(5s) == std::future_status::ready, "nobody woke up the waiting thread");
    CHECK(other.get());
}

TEST_CASE("an exception gives the connection back as well") {
    Counting c;
    Pool pool(1, c.open());
    CHECK_THROWS_AS(([&] {
                        auto db = pool.acquire(1s);
                        throw std::runtime_error("oops");
                    }()),
                    std::runtime_error);
    CHECK_NOTHROW(pool.acquire(50ms));
}

TEST_CASE("a lease can be moved and gives back once") {
    CHECK(!std::is_copy_constructible_v<Pool::Lease>);
    Counting c;
    Pool pool(2, c.open());
    {
        auto a = pool.acquire(1s);
        auto b = pool.acquire(1s);
        Database* second = &*b;
        Pool::Lease moved(std::move(a));
        moved = std::move(b);
        CHECK(&*moved == second);
    }
    auto x = pool.acquire(50ms);
    auto y = pool.acquire(50ms);
    CHECK_MESSAGE(&*x != &*y, "two leases for the same connection");
    CHECK_THROWS_AS(pool.acquire(20ms), PoolTimeout);
    CHECK(c.opened.load() == 2);
}

TEST_CASE("nobody inherits a transaction") {
    Counting c;
    Pool pool(1, c.open());
    {
        auto db = pool.acquire(1s);
        db->exec("CREATE TABLE t (n); BEGIN; INSERT INTO t VALUES (1)");
    }
    auto db = pool.acquire(1s);
    CHECK_MESSAGE(sqlite3_get_autocommit(db->get()) != 0, "the transaction of the last borrower is still open");
    Statement s(*db, "SELECT count(*) FROM t");
    s.step();
    CHECK(s.integer(0) == 0);
}

TEST_CASE("opening fails, and later it works again") {
    int calls = 0;
    Pool pool(1, [&]() -> Database {
        if (++calls <= 2) throw std::runtime_error("server not reachable");
        return Database(":memory:");
    });
    for (int i = 0; i < 2; ++i) {
        std::string what;
        try {
            auto db = pool.acquire(50ms);
        } catch (const std::exception& e) {
            what = e.what();
        }
        CHECK_MESSAGE(what == "server not reachable", "a failed attempt must not use up a place. Got: " << what);
    }
    CHECK_NOTHROW(pool.acquire(50ms));
}

TEST_CASE("opening one doesn't block giving back another") {
    std::latch opening(1), go_on(1);
    std::atomic<int> calls = 0;
    Pool pool(2, [&] {
        if (++calls == 2) {
            opening.count_down();
            go_on.wait();
        }
        return Database(":memory:");
    });
    std::optional first = pool.acquire(1s);
    auto second = std::async(std::launch::async, [&] { auto db = pool.acquire(5s); });
    auto returned = std::async(std::launch::async, [&] {
        opening.wait();
        first.reset();
    });
    bool free = returned.wait_for(3s) == std::future_status::ready;
    go_on.count_down();
    returned.wait();
    second.wait();
    CHECK_MESSAGE(free, "the pool held its mutex while a connection was being opened");
}

TEST_CASE("many threads, few connections, one file") {
    auto file = fs::temp_directory_path() / ("cppling_pool_" + std::to_string(::getpid()) + ".db");
    fs::remove(file);
    Database(file.string()).exec("CREATE TABLE counter (n INTEGER); INSERT INTO counter VALUES (0)");
    std::atomic<int> opened = 0, in_use = 0, most = 0;
    {
        Pool pool(3, [&] {
            ++opened;
            Database db(file.string());
            db.exec("PRAGMA synchronous = OFF");
            return db;
        });
        std::vector<std::jthread> threads;
        for (int t = 0; t < 8; ++t)
            threads.emplace_back([&] {
                for (int i = 0; i < 10; ++i) {
                    auto db = pool.acquire(20s);
                    int now = ++in_use;
                    for (int m = most; now > m && !most.compare_exchange_weak(m, now);) {
                    }
                    db->exec("BEGIN IMMEDIATE; UPDATE counter SET n = n + 1; COMMIT");
                    --in_use;
                }
            });
    }
    {
        Database db(file.string());
        Statement s(db, "SELECT n FROM counter");
        s.step();
        CHECK(s.integer(0) == 80);
    }
    CHECK(opened.load() <= 3);
    CHECK(most.load() <= 3);
    fs::remove(file);
}
