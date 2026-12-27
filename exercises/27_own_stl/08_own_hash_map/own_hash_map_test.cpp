#include "own_hash_map.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <map>
#include <random>
#include <string>
#include <vector>

namespace {
// The key itself is the hash, so the tests can choose the home slot.
struct Key {
    static inline long comparisons = 0;
    int id = 0;
    friend bool operator==(const Key& a, const Key& b) {
        ++comparisons;
        return a.id == b.id;
    }
};
struct IdHash {
    std::size_t operator()(const Key& k) const { return std::size_t(k.id); }
};
using Map = FlatMap<Key, int, IdHash>;

struct SameHash {
    std::size_t operator()(int) const { return 7; }
};
}  // namespace

TEST_CASE("values are stored and found") {
    FlatMap<std::string, int> m;
    CHECK(m.size() == 0);
    CHECK(m.capacity() == 0);
    CHECK(m.find("one") == nullptr);
    CHECK_FALSE(m.erase("one"));
    m["one"] = 1;
    m["two"] = 2;
    m["one"] += 10;
    CHECK(m.size() == 2);
    REQUIRE(m.find("one") != nullptr);
    CHECK(*m.find("one") == 11);
    CHECK(m["three"] == 0);
    CHECK(m.size() == 3);
}

TEST_CASE("the map grows before it gets too full") {
    Map m;
    for (int i = 0; i < 1000; ++i) {
        m[{i * 3}] = i;
        REQUIRE(m.capacity() >= 8);
        REQUIRE_MESSAGE((m.capacity() & (m.capacity() - 1)) == 0, "the capacity " << m.capacity() << " is not a power of two");
        REQUIRE_MESSAGE(m.size() * 4 <= m.capacity() * 3, m.size() << " elements in " << m.capacity() << " slots");
    }
    CHECK(m.size() == 1000);
    CHECK_MESSAGE(m.capacity() == 2048, "1000 elements fit into 2048 slots, but not into 1024");
    for (int i = 0; i < 1000; ++i) {
        CAPTURE(i);
        REQUIRE(m.find({i * 3}) != nullptr);
        CHECK(*m.find({i * 3}) == i);
        CHECK(m.find({i * 3 + 1}) == nullptr);
    }
}

TEST_CASE("using a key that is present doesn't make the map grow") {
    Map m;
    for (int i = 0; i < 6; ++i) m[{i}] = i;  // 6 of 8 slots: exactly 3/4
    CHECK(m.capacity() == 8);
    const int* value = m.find({3});
    m[{3}] = 33;
    CHECK(m.capacity() == 8);
    CHECK(m.find({3}) == value);
    m[{6}] = 6;
    CHECK(m.capacity() == 16);
}

TEST_CASE("keys with the same home are told apart, also around the end of the array") {
    Map m;
    for (int id : {7, 15, 23, 6}) m[{id}] = id * 10;  // with 8 slots: homes 7, 7, 7 and 6
    CHECK(m.capacity() == 8);
    for (int id : {7, 15, 23, 6}) {
        REQUIRE(m.find({id}) != nullptr);
        CHECK(*m.find({id}) == id * 10);
    }
    CHECK(m.find({31}) == nullptr);
}

TEST_CASE("erasing leaves no hole that hides others") {
    const std::vector<int> ids{2, 10, 18, 3, 7, 15};
    for (int gone : ids) {
        CAPTURE(gone);
        Map m;
        for (int id : ids) m[{id}] = id;
        CHECK(m.erase({gone}));
        CHECK_FALSE(m.erase({gone}));
        CHECK(m.size() == ids.size() - 1);
        for (int id : ids) {
            CAPTURE(id);
            const int* v = m.find({id});
            if (id == gone) {
                CHECK(v == nullptr);
            } else {
                REQUIRE_MESSAGE(v != nullptr, "this key is still in the map, but a search doesn't find it any more");
                CHECK(*v == id);
            }
        }
    }
}

TEST_CASE("an element in its home slot stays there when a neighbour goes") {
    Map m;
    m[{2}] = 2;
    m[{3}] = 3;
    m.erase({2});
    Key::comparisons = 0;
    REQUIRE(m.find({3}) != nullptr);
    CHECK(Key::comparisons == 1);
}

TEST_CASE("a map in which elements come and go doesn't grow or slow down") {
    Map m;
    for (int i = 0; i < 20000; ++i) {
        m[{i}] = i;
        if (i >= 40) CHECK(m.erase({i - 40}));
    }
    CHECK(m.size() == 40);
    CHECK_MESSAGE(m.capacity() == 64, "there were never more than 41 elements");
    Key::comparisons = 0;
    for (int i = 0; i < 1000; ++i) CHECK(m.find({-i}) == nullptr);
    CHECK_MESSAGE(Key::comparisons < 45000, "1000 searches for missing keys took " << Key::comparisons << " comparisons");
}

TEST_CASE("even the worst hash function gives right results") {
    FlatMap<int, int, SameHash> m;
    for (int i = 0; i < 100; ++i) m[i] = i;
    for (int i = 0; i < 100; i += 2) CHECK(m.erase(i));
    CHECK(m.size() == 50);
    for (int i = 0; i < 100; ++i) CHECK((m.find(i) != nullptr) == (i % 2 == 1));
}

TEST_CASE("it agrees with std::map over a long random life") {
    Map m;
    std::map<int, int> model;
    std::mt19937 random(99);
    for (int step = 0; step < 20000; ++step) {
        const int id = int(random() % 300) * 8 + int(random() % 3);  // homes are crowded
        if (random() % 2) {
            m[{id}] = step;
            model[id] = step;
        } else {
            REQUIRE(m.erase({id}) == (model.erase(id) == 1));
        }
        REQUIRE(m.size() == model.size());
    }
    std::map<int, int> content;
    m.for_each([&](const Key& k, int v) { content[k.id] = v; });
    CHECK((content == model));
    for (int id = 0; id < 2400; ++id) {
        const int* v = m.find({id});
        REQUIRE((v != nullptr) == model.contains(id));
        if (v) REQUIRE(*v == model[id]);
    }
}
