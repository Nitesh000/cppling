#include "own_function.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
int twice(int x) { return 2 * x; }

// Returns the address of its own data, so we can see where it lives.
template <std::size_t Bytes>
struct WhereAmI {
    std::array<char, Bytes> data{};
    const void* operator()() const { return this; }
};

template <class F>
bool at_home(const F& function) {
    auto* p = static_cast<const std::byte*>(function());
    auto* object = reinterpret_cast<const std::byte*>(&function);
    return !std::less<>{}(p, object) && std::less<>{}(p, object + sizeof function);
}

struct Spy {
    static inline int alive = 0, copies = 0;
    std::array<char, 8> small{};
    Spy() { ++alive; }
    Spy(const Spy&) {
        ++alive;
        ++copies;
    }
    Spy(Spy&&) noexcept { ++alive; }
    ~Spy() { --alive; }
    int operator()() const { return 7; }
};
struct BigSpy : Spy {
    std::array<char, 100> more{};
};

// Moving may throw, so it doesn't belong into the buffer.
struct Risky {
    Risky() = default;
    Risky(const Risky&) {}
    Risky(Risky&&) noexcept(false) {}
    const void* operator()() const { return this; }
};
}  // namespace

TEST_CASE("it holds functions, lambdas and function objects") {
    Function<int(int)> f = twice;
    REQUIRE(f);
    CHECK(f(21) == 42);
    int offset = 10;
    f = [offset](int x) { return x + offset; };
    REQUIRE(f);
    CHECK(f(1) == 11);
    f = [&offset](int x) { return offset += x; };
    CHECK(f(5) == 15);
    CHECK(offset == 15);
    Function<std::string(const std::string&, int)> repeat = [](const std::string& s, int n) {
        std::string r;
        while (n-- > 0) r += s;
        return r;
    };
    REQUIRE(repeat);
    CHECK(repeat("ab", 3) == "ababab");
    Function<bool(int, int)> less = std::less<>{};
    CHECK(less(1, 2));
}

TEST_CASE("an empty function says so") {
    Function<int()> f;
    CHECK_FALSE(f);
    CHECK_THROWS_AS(f(), std::bad_function_call);
    f = [] { return 1; };
    CHECK(f);
    f = Function<int()>();
    CHECK_FALSE(f);
}

TEST_CASE("the result can be converted or ignored") {
    int calls = 0;
    Function<void()> f = [&] { return ++calls; };
    f();
    CHECK(calls == 1);
    Function<double(int)> g = twice;
    CHECK(g(4) == 8.0);
}

TEST_CASE("arguments are passed on, not copied") {
    Function<int(std::unique_ptr<int>)> f = [](std::unique_ptr<int> p) { return *p; };
    CHECK(f(std::make_unique<int>(5)) == 5);
    Function<void(std::vector<int>&)> add = [](std::vector<int>& v) { v.push_back(1); };
    std::vector<int> v;
    add(v);
    CHECK_MESSAGE(v.size() == 1, "a reference should reach the original object");
}

TEST_CASE("objects with a state keep it, and copies have a state of their own") {
    Function<int()> counter = [n = 0]() mutable { return ++n; };
    REQUIRE(counter);
    counter();
    CHECK(counter() == 2);
    Function<int()> copy = counter;
    REQUIRE(copy);
    CHECK(counter() == 3);
    CHECK_MESSAGE(copy() == 3, "the copy starts where the original was, and then goes its own way");
    CHECK(counter() == 4);
}

TEST_CASE("small objects live inside, large ones on the heap") {
    CHECK(at_home(Function<const void*()>(WhereAmI<1>{})));
    CHECK(at_home(Function<const void*()>(WhereAmI<16>{})));
    CHECK_FALSE(at_home(Function<const void*()>(WhereAmI<17>{})));
    CHECK_FALSE(at_home(Function<const void*()>(WhereAmI<200>{})));
    CHECK_FALSE_MESSAGE(at_home(Function<const void*()>(Risky{})), "moving this object may throw, but moving a Function must not");
    CHECK(sizeof(Function<void()>) <= 48);
}

TEST_CASE("moving a function") {
    CHECK(std::is_nothrow_move_constructible_v<Function<int()>>);
    Function<const void*()> small = WhereAmI<8>{};
    Function<const void*()> moved = std::move(small);
    CHECK_MESSAGE(at_home(moved), "does the new Function point into the buffer of the old one?");
    CHECK_FALSE(small);
    Function<const void*()> large = WhereAmI<200>{};
    const void* place = large();
    moved = std::move(large);
    CHECK_MESSAGE(moved() == place, "an object on the heap can stay where it is");
    CHECK_FALSE(large);
}

TEST_CASE("every object is destroyed, and moving makes no copies") {
    {
        Function<int()> a = Spy{};
        Function<int()> b = BigSpy{};
        CHECK(Spy::alive == 2);
        CHECK_MESSAGE(Spy::copies == 0, "the objects were temporary, so they can be moved in");
        Function<int()> c = std::move(a), d = std::move(b);
        CHECK(Spy::copies == 0);
        CHECK(Spy::alive == 2);
        REQUIRE(c);
        REQUIRE(d);
        CHECK(c() == 7);
        CHECK(d() == 7);
        a = c;
        b = d;
        CHECK(Spy::copies == 2);
        CHECK(Spy::alive == 4);
        const auto& same = a;
        a = same;
        CHECK(a() == 7);
        a = b;
        b = c;
        CHECK(Spy::alive == 4);
    }
    CHECK(Spy::alive == 0);
}

TEST_CASE("only what can be called is accepted") {
    CHECK(std::is_constructible_v<Function<int(int)>, int (*)(int)>);
    CHECK_FALSE(std::is_constructible_v<Function<int(int)>, std::string>);
    CHECK_FALSE(std::is_constructible_v<Function<int(int)>, int (*)(int, int)>);
}
