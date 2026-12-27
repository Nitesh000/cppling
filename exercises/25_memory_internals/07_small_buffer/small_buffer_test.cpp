#include "small_buffer.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
using Small = SmallVector<int, 4>;

Small numbers(int n) {
    Small v;
    for (int i = 1; i <= n; ++i) v.push_back(i);
    return v;
}

// Do the elements live inside the object?
bool at_home(const Small& v) {
    auto* object = reinterpret_cast<const std::byte*>(&v);
    auto* data = reinterpret_cast<const std::byte*>(v.data());
    return !std::less<>{}(data, object) && std::less<>{}(data, object + sizeof v);
}

void expect(const Small& v, int n) {
    REQUIRE(v.size() == std::size_t(n));
    CHECK(v.capacity() >= v.size());
    CHECK(v.is_small() == at_home(v));
    for (int i = 0; i < n; ++i) {
        CAPTURE(i);
        CHECK(v[std::size_t(i)] == i + 1);
    }
}
}  // namespace

TEST_CASE("up to N elements stay inside the object") {
    Small v;
    for (int i = 1; i <= 4; ++i) {
        v.push_back(i);
        REQUIRE(v.size() == std::size_t(i));
        CHECK(at_home(v));
    }
    expect(v, 4);
}

TEST_CASE("one more element moves everything to the heap") {
    Small v = numbers(5);
    expect(v, 5);
    CHECK_FALSE(at_home(v));
    expect(numbers(1000), 1000);
}

TEST_CASE("the capacity at least doubles") {
    Small v;
    int moves = 0;
    const int* last = v.data();
    for (int i = 0; i < 4096; ++i) {
        v.push_back(i);
        REQUIRE(v.size() == std::size_t(i + 1));
        moves += v.data() != last;
        last = v.data();
    }
    CHECK_MESSAGE(moves <= 10, "the elements moved " << moves << " times for 4096 elements");
}

TEST_CASE("an element of the vector itself can be pushed") {
    Small v = numbers(4);
    REQUIRE(v.size() == 4);
    v.push_back(v[0]);
    REQUIRE(v.size() == 5);
    CHECK(v[4] == 1);
}

TEST_CASE("copies are independent") {
    for (int n : {0, 3, 4, 5, 50}) {
        CAPTURE(n);
        Small original = numbers(n);
        Small copy = original;
        expect(copy, n);
        original.push_back(99);
        if (n > 0) original[0] = 77;
        expect(copy, n);
    }
}

TEST_CASE("moving takes heap memory over") {
    Small original = numbers(50);
    const int* data = original.data();
    Small moved = std::move(original);
    expect(moved, 50);
    CHECK_MESSAGE(moved.data() == data, "the elements were copied instead of taken over");
    expect(original, 0);
    CHECK_MESSAGE(at_home(original), "the moved-from vector must forget the memory it gave away");
    original.push_back(1);
    expect(original, 1);
}

TEST_CASE("moving a small vector copies the buffer") {
    Small moved;
    {
        Small original = numbers(3);
        Small second = std::move(original);
        expect(second, 3);
        CHECK_MESSAGE(at_home(second), "does the new vector point into the old one?");
        expect(original, 0);
        moved = std::move(second);
    }
    expect(moved, 3);
    CHECK(at_home(moved));
}

TEST_CASE("assignment works in all combinations") {
    for (int from : {0, 2, 4, 5, 20})
        for (int to : {0, 3, 6, 30}) {
            CAPTURE(from);
            CAPTURE(to);
            const Small source = numbers(from);
            Small target = numbers(to);
            target = source;
            expect(target, from);
            expect(source, from);
            Small again = numbers(to);
            again = std::move(target);
            expect(again, from);
        }
}

TEST_CASE("assigning a vector to itself changes nothing") {
    for (int n : {3, 9}) {
        Small v = numbers(n);
        const Small& same = v;
        v = same;
        expect(v, n);
    }
}

TEST_CASE("a std::vector can move SmallVectors around while it grows") {
    static_assert(std::is_nothrow_move_constructible_v<Small>);
    std::vector<Small> all;
    for (int i = 0; i < 40; ++i) all.push_back(numbers(i % 8));
    for (int i = 0; i < 40; ++i) expect(all[std::size_t(i)], i % 8);
}
