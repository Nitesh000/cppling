#include "policy_queue.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <deque>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>

template <class Q>
static std::string drain(Q& q) {
    std::string out;
    while (auto x = q.pop()) out += std::to_string(*x) + " ";
    return out;
}

TEST_CASE("the default still drops the new item") {
    BoundedQueue<int> q(2);
    CHECK(q.push(1));
    CHECK(q.push(2));
    CHECK_FALSE(q.push(3));
    CHECK(drain(q) == "1 2 ");
}

TEST_CASE("DropOldest makes room at the front") {
    BoundedQueue<int, DropOldest, NoLock> q(2);
    q.push(1);
    q.push(2);
    CHECK(q.push(3));
    CHECK(q.push(4));
    CHECK(q.size() == 2);
    CHECK(drain(q) == "3 4 ");
}

TEST_CASE("DropOldest survives a queue without any room") {
    BoundedQueue<int, DropOldest, NoLock> q(0);
    CHECK_FALSE_MESSAGE(q.push(1), "there is no oldest item that could go");
    CHECK(q.size() == 0);
}

TEST_CASE("ThrowWhenFull never loses anything in silence") {
    BoundedQueue<int, ThrowWhenFull, NoLock> q(1);
    CHECK(q.push(1));
    CHECK_THROWS_AS(q.push(2), std::overflow_error);
    CHECK(drain(q) == "1 ");
}

struct CountingLock {
    static inline int locked = 0, unlocked = 0;
    void lock() { ++locked; }
    void unlock() { ++unlocked; }
};

TEST_CASE("every call locks once and always unlocks") {
    CountingLock::locked = CountingLock::unlocked = 0;
    BoundedQueue<int, ThrowWhenFull, CountingLock> q(1);
    q.push(1);
    CHECK(CountingLock::locked == 1);
    (void)q.size();
    CHECK(CountingLock::locked == 2);
    CHECK_THROWS(q.push(2));
    CHECK_MESSAGE(CountingLock::unlocked == 3, "a policy that throws must not leave the lock closed");
    q.pop();
    q.pop();
    CHECK(CountingLock::locked == 5);
    CHECK(CountingLock::unlocked == 5);
}

struct DropAll {
    static inline int asked = 0;
    template <class Items>
    static bool make_room(Items& items) {
        ++asked;
        items.clear();
        return true;
    }
};

TEST_CASE("other people can write policies too") {
    DropAll::asked = 0;
    BoundedQueue<int, DropAll, NoLock> q(3);
    for (int i = 1; i <= 3; ++i) q.push(i);
    CHECK_MESSAGE(DropAll::asked == 0, "make_room is only needed when the queue is full");
    q.push(4);
    CHECK(DropAll::asked == 1);
    CHECK(drain(q) == "4 ");
}

TEST_CASE("without a lock the lock takes no space") {
    struct Minimum {
        std::deque<int> items;
        std::size_t capacity;
    };
    CHECK(sizeof(BoundedQueue<int, DropNewest, NoLock>) == sizeof(Minimum));
    CHECK(sizeof(BoundedQueue<int, DropNewest, std::mutex>) >= sizeof(Minimum) + sizeof(std::mutex));
}

TEST_CASE("items that can only be moved are fine") {
    BoundedQueue<std::unique_ptr<int>, DropOldest, NoLock> q(1);
    q.push(std::make_unique<int>(1));
    q.push(std::make_unique<int>(2));
    auto x = q.pop();
    REQUIRE(x.has_value());
    CHECK(**x == 2);
}
