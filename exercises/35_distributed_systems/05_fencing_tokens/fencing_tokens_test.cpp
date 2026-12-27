#include "fencing_tokens.hpp"

#include <doctest/doctest.h>

#include <string>

TEST_CASE("only one worker has the lock at a time") {
    LockService locks(100);
    const auto lease = locks.acquire("w1", 0);
    REQUIRE(lease);
    CHECK(lease->owner == "w1");
    CHECK(lease->ends == 100);
    CHECK_FALSE(locks.acquire("w2", 50));
    CHECK_FALSE(locks.acquire("w1", 99));
    CHECK_MESSAGE(locks.acquire("w2", 100), "the first lease is over at 100");
}

TEST_CASE("every lease has a larger token than all before") {
    LockService locks(100);
    const auto a = locks.acquire("w1", 0);
    REQUIRE(a);
    const auto b = locks.acquire("w2", 200);  // the first one ran out
    REQUIRE(b);
    CHECK_MESSAGE(b->token > a->token, "the lease of w1 ran out, then w2 got a new one");
    locks.release(*b);
    const auto c = locks.acquire("w1", 210);  // the second one was given back
    REQUIRE(c);
    CHECK_MESSAGE(c->token > b->token, "w2 gave its lease back, then w1 got a new one");
    const auto d = locks.acquire("w1", 500);
    REQUIRE(d);
    CHECK_MESSAGE(d->token > c->token, "a new lease for the same worker is still a new lease");
}

TEST_CASE("a valid lease can be extended") {
    LockService locks(100);
    auto lease = locks.acquire("w1", 0);
    REQUIRE(lease);
    CHECK(locks.renew(*lease, 60));
    CHECK(lease->ends == 160);
    CHECK_FALSE_MESSAGE(locks.acquire("w2", 150), "w1 extended its lease until 160");
    CHECK(locks.renew(*lease, 159));
    CHECK(lease->ends == 259);
}

TEST_CASE("a lease that is over can't be extended") {
    LockService locks(100);
    auto lease = locks.acquire("w1", 0);
    REQUIRE(lease);
    CHECK_FALSE_MESSAGE(locks.renew(*lease, 100), "it was over at 100, even if nobody else wanted the lock");
    auto other = locks.acquire("w2", 120);
    REQUIRE(other);
    CHECK_FALSE_MESSAGE(locks.renew(*lease, 130), "the lock belongs to w2 now");
    CHECK_FALSE_MESSAGE(locks.acquire("w3", 219), "w2 has the lock until 220");
}

TEST_CASE("an old lease of the same worker can't extend the new one") {
    LockService locks(100);
    auto old = locks.acquire("w1", 0);
    REQUIRE(old);
    auto current = locks.acquire("w1", 100);
    REQUIRE(current);
    CHECK_FALSE_MESSAGE(locks.renew(*old, 150), "w1 has another lease now, this one is history");
    CHECK(locks.renew(*current, 150));
}

TEST_CASE("giving back an old lease doesn't take the lock away from its new owner") {
    LockService locks(100);
    const auto old = locks.acquire("w1", 0);
    REQUIRE(old);
    const auto current = locks.acquire("w2", 150);
    REQUIRE(current);
    locks.release(*old);
    CHECK_FALSE_MESSAGE(locks.acquire("w3", 160), "w2 still has a valid lease");
    locks.release(*current);
    CHECK_MESSAGE(locks.acquire("w3", 170), "w2 gave the lock back");
}

TEST_CASE("the storage refuses a worker that slept through the end of its lease") {
    LockService locks(100);
    Storage storage;
    const auto a = locks.acquire("w1", 0);
    REQUIRE(a);
    CHECK(storage.write("report", "draft of w1", a->token));
    // w1 is paused here, for a long time
    const auto b = locks.acquire("w2", 500);
    REQUIRE(b);
    CHECK(storage.write("report", "final version of w2", b->token));
    // w1 wakes up and goes on where it stopped
    CHECK_FALSE(storage.write("report", "draft of w1, page 2", a->token));
    CHECK(storage.read("report") == "final version of w2");
    CHECK_FALSE_MESSAGE(storage.write("appendix", "from w1", a->token), "one lock protects all files, so w1 may not touch this one either");
    CHECK(storage.read("appendix") == "");
    CHECK_MESSAGE(storage.write("report", "final version, typo fixed", b->token), "the owner may write as often as it likes");
}
