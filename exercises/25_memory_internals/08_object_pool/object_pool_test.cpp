#include "object_pool.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
struct Bullet {
    static inline int alive = 0;
    std::string owner;
    double speed;
    Bullet(std::string o, double s) : owner(std::move(o)), speed(s) {
        if (speed < 0) throw std::invalid_argument("bullets fly forward");
        ++alive;
    }
    Bullet(const Bullet&) = delete;
    ~Bullet() { --alive; }
};
}  // namespace

TEST_CASE("objects are constructed and destroyed") {
    ObjectPool<Bullet, 4> pool;
    CHECK(pool.capacity() == 0);
    Bullet* b = pool.create("the player with a very long nickname", 3.5);
    REQUIRE(b != nullptr);
    CHECK(b->owner == "the player with a very long nickname");
    CHECK(b->speed == 3.5);
    CHECK(Bullet::alive == 1);
    CHECK(pool.in_use() == 1);
    CHECK(pool.capacity() == 4);
    pool.destroy(b);
    CHECK(Bullet::alive == 0);
    CHECK(pool.in_use() == 0);
    pool.destroy(nullptr);
    CHECK_MESSAGE(pool.in_use() == 0, "destroying nullptr should do nothing");
}

TEST_CASE("the pool grows by chunks, and objects never move") {
    ObjectPool<Bullet, 4> pool;
    std::vector<Bullet*> all;
    for (int i = 0; i < 10; ++i) all.push_back(pool.create("p" + std::to_string(i), i));
    CHECK(pool.in_use() == 10);
    CHECK(pool.capacity() == 12);
    CHECK_MESSAGE(std::set<Bullet*>(all.begin(), all.end()).size() == 10, "two living objects share an address");
    for (int i = 0; i < 10; ++i) CHECK(all[std::size_t(i)]->owner == "p" + std::to_string(i));
    for (auto* b : all) pool.destroy(b);
    CHECK(Bullet::alive == 0);
}

TEST_CASE("freed places are used again, the latest first") {
    ObjectPool<Bullet, 8> pool;
    Bullet* a = pool.create("a", 1);
    Bullet* b = pool.create("b", 1);
    Bullet* c = pool.create("c", 1);
    pool.destroy(a);
    pool.destroy(c);
    CHECK(pool.create("d", 1) == c);
    CHECK(pool.create("e", 1) == a);
    CHECK(b->owner == "b");
    CHECK(pool.capacity() == 8);
    for (auto* p : {a, b, c}) pool.destroy(p);
}

TEST_CASE("a busy pool stops asking for memory") {
    ObjectPool<Bullet, 16> pool;
    std::vector<Bullet*> flying;
    for (int round = 0; round < 1000; ++round) {
        for (int i = 0; i < 16; ++i) flying.push_back(pool.create("x", i));
        for (auto* b : flying) pool.destroy(b);
        flying.clear();
    }
    CHECK_MESSAGE(pool.capacity() == 16, "never more than 16 objects lived at the same time");
    CHECK(Bullet::alive == 0);
}

TEST_CASE("a constructor that throws doesn't lose the place") {
    ObjectPool<Bullet, 2> pool;
    Bullet* a = pool.create("a", 1);
    for (int i = 0; i < 5; ++i) CHECK_THROWS_AS(pool.create("wrong", -1), std::invalid_argument);
    CHECK(pool.in_use() == 1);
    Bullet* b = pool.create("b", 1);
    CHECK_MESSAGE(pool.capacity() == 2, "there was still a free place in the first chunk");
    CHECK(a->owner == "a");
    pool.destroy(a);
    pool.destroy(b);
}

TEST_CASE("make returns a pointer that cleans up") {
    ObjectPool<Bullet> pool;
    {
        auto a = pool.make("a", 1);
        auto b = std::move(a);
        CHECK(b->owner == "a");
        CHECK(pool.in_use() == 1);
        CHECK_THROWS_AS(pool.make("wrong", -1), std::invalid_argument);
        CHECK(pool.in_use() == 1);
    }
    CHECK_MESSAGE(pool.in_use() == 0, "the unique_ptr is gone, but the object is still there");
    CHECK(Bullet::alive == 0);
}

TEST_CASE("types smaller than a pointer, and strictly aligned ones, work too") {
    ObjectPool<char, 3> letters;
    char* a = letters.create('a');
    char* b = letters.create('b');
    CHECK(*a == 'a');
    CHECK(*b == 'b');
    letters.destroy(a);
    letters.destroy(b);

    struct alignas(64) Wide {
        int x = 5;
    };
    ObjectPool<Wide, 3> wide;
    Wide* w = wide.create();
    CHECK(reinterpret_cast<std::uintptr_t>(w) % 64 == 0);
    CHECK(w->x == 5);
    wide.destroy(w);
}
