#include "crooked_arena.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <string>
#include <utility>
#include <vector>

namespace {
bool aligned(const void* p, std::size_t alignment) { return reinterpret_cast<std::uintptr_t>(p) % alignment == 0; }

std::vector<std::string> destroyed;
struct Noisy {
    std::string name;
    explicit Noisy(std::string n) : name(std::move(n)) {}
    ~Noisy() { destroyed.push_back(name); }
};
}  // namespace

TEST_CASE("every address fits the alignment that was asked for") {
    Arena arena(4096);
    for (std::size_t alignment : {1, 8, 2, 16, 4, 64, 1, 32, 8}) {
        void* p = arena.allocate(3, alignment);
        CAPTURE(alignment);
        CHECK(aligned(p, alignment));
    }
}

TEST_CASE("the gap is no bigger than necessary") {
    Arena arena(256);
    arena.allocate(1, 1);
    arena.allocate(8, 8);
    CHECK_MESSAGE(arena.used() == 16, "1 byte, a gap of 7, then 8 bytes");
    arena.allocate(8, 8);
    CHECK_MESSAGE(arena.used() == 24, "the position was aligned already, so no gap was needed");
}

TEST_CASE("the block can be filled to the last byte, but not further") {
    Arena arena(64);
    arena.allocate(60, 1);
    CHECK_THROWS_AS(arena.allocate(5, 1), std::bad_alloc);
    CHECK_THROWS_AS_MESSAGE(arena.allocate(4, 8), std::bad_alloc, "4 bytes are left, but the next address divisible by 8 is behind the end");
    CHECK_MESSAGE(arena.used() == 60, "a failed request must not change the arena");
    CHECK_NOTHROW(arena.allocate(4, 1));
    CHECK(arena.used() == 64);
}

TEST_CASE("a ridiculous size is refused") {
    Arena arena(128);
    arena.allocate(16, 1);
    const auto huge = std::numeric_limits<std::size_t>::max();
    CHECK_THROWS_AS_MESSAGE(arena.allocate(huge, 1), std::bad_alloc, "what is used + size for a really big size?");
    CHECK_THROWS_AS(arena.allocate(huge - 15, 1), std::bad_alloc);
    CHECK_THROWS_AS(arena.allocate(huge - 7, 8), std::bad_alloc);
    CHECK(arena.used() == 16);
}

TEST_CASE("reset destroys the newest object first") {
    destroyed.clear();
    Arena arena(1024);
    arena.make<Noisy>("connection");
    arena.make<int>(42);
    arena.make<Noisy>("request, which uses the connection");
    arena.make<Noisy>("answer");
    arena.reset();
    CHECK(destroyed == std::vector<std::string>{"answer", "request, which uses the connection", "connection"});
    CHECK(arena.used() == 0);
}

TEST_CASE("every object is destroyed exactly once") {
    destroyed.clear();
    {
        Arena arena(1024);
        arena.make<Noisy>("first");
        arena.reset();
        CHECK(destroyed.size() == 1);
        arena.reset();
        CHECK_MESSAGE(destroyed.size() == 1, "the second reset destroyed an object that was already gone");
        arena.make<Noisy>("second");
    }
    CHECK(destroyed == std::vector<std::string>{"first", "second"});
}

TEST_CASE("objects of many types live next to each other") {
    Arena arena(4096);
    auto& c = arena.make<char>('c');
    auto& d = arena.make<double>(2.5);
    auto& s = arena.make<std::string>(200, 's');
    auto& b = arena.make<bool>(true);
    auto& n = arena.make<long>(7L);
    CHECK(c == 'c');
    CHECK(d == 2.5);
    CHECK(s.size() == 200);
    CHECK(b);
    CHECK(n == 7);
}
