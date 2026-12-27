#include "own_vector.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "tracked.hpp"

namespace {
Vector<Tracked> numbers(int n) {
    Vector<Tracked> v;
    for (int i = 0; i < n; ++i) v.emplace_back(i);
    return v;
}

std::vector<int> values(const Vector<Tracked>& v) {
    std::vector<int> r;
    for (const auto& t : v) r.push_back(t.value);
    return r;
}
using Ints = std::vector<int>;

// Counts objects correctly, but its move constructor doesn't promise anything.
struct RiskyMove {
    static inline int copies = 0, moves = 0, copies_left = -1;
    std::string text;
    explicit RiskyMove(std::string t) : text(std::move(t)) {}
    RiskyMove(const RiskyMove& o) : text(o.text) {
        if (copies_left == 0) throw std::runtime_error("this copy fails");
        if (copies_left > 0) --copies_left;
        ++copies;
    }
    RiskyMove(RiskyMove&& o) noexcept(false) : text(std::move(o.text)) { ++moves; }
};
}  // namespace

TEST_CASE("elements are added, used and removed") {
    Vector<std::string> v;
    CHECK(v.size() == 0);
    v.push_back("a text that is too long for the small buffer");
    v.emplace_back(3, 'x');
    CHECK(v.size() == 2);
    CHECK(v[1] == "xxx");
    v.pop_back();
    CHECK(v.size() == 1);
    CHECK(v[0].starts_with("a text"));
}

TEST_CASE("every object is created and destroyed properly") {
    Tracked::reset();
    {
        auto v = numbers(100);
        REQUIRE(v.size() == 100);
        CHECK_MESSAGE(Tracked::alive == 100, "there should be one object per element, and none in the spare capacity");
        v.pop_back();
        CHECK(Tracked::alive == 99);
        CHECK(v[98].value == 98);
        v.clear();
        CHECK(Tracked::alive == 0);
        CHECK(v.size() == 0);
        v.emplace_back(5);
        CHECK(v[0].value == 5);
    }
    CHECK(Tracked::alive == 0);
    CHECK_MESSAGE(Tracked::misuse == 0, "something was assigned to, or destroyed in, memory without an object");
}

TEST_CASE("the capacity grows by doubling") {
    Vector<int> v;
    int changes = 0;
    std::size_t last = 0;
    for (int i = 0; i < 10000; ++i) {
        v.push_back(i);
        if (v.capacity() != last) ++changes;
        last = v.capacity();
    }
    CHECK(v[9999] == 9999);
    CHECK_MESSAGE(changes <= 16, "the capacity changed " << changes << " times for 10000 elements");
}

TEST_CASE("reserve prevents growing, and never shrinks") {
    Tracked::reset();
    Vector<Tracked> v;
    v.reserve(50);
    CHECK(v.capacity() >= 50);
    CHECK(v.size() == 0);
    CHECK_MESSAGE(Tracked::alive == 0, "reserve gets memory, but creates no elements");
    const Tracked* data = v.data();
    for (int i = 0; i < 50; ++i) v.emplace_back(i);
    CHECK(v.data() == data);
    CHECK(Tracked::moves + Tracked::copies == 0);
    v.reserve(1);
    CHECK(v.capacity() >= 50);
}

TEST_CASE("growing moves elements whose move can't fail") {
    Tracked::reset();
    auto v = numbers(1);
    v.reserve(v.capacity() + 1);
    CHECK(Tracked::copies == 0);
    CHECK(Tracked::moves == 1);

    Vector<std::unique_ptr<int>> pointers;  // can't be copied at all
    for (int i = 0; i < 20; ++i) pointers.push_back(std::make_unique<int>(i));
    CHECK(*pointers[19] == 19);
}

TEST_CASE("an element of the vector itself can be added") {
    Vector<std::string> v;
    v.push_back("the first text, long enough to live on the heap");
    for (int i = 0; i < 40; ++i) {
        v.push_back(v[0]);
        REQUIRE(v[v.size() - 1] == v[0]);
    }
}

TEST_CASE("elements with a risky move are copied, and a failure changes nothing") {
    RiskyMove::copies = RiskyMove::moves = 0;
    RiskyMove::copies_left = -1;
    Vector<RiskyMove> v;
    v.reserve(4);
    for (const char* t : {"a", "b", "c"}) v.emplace_back(t);
    while (v.size() < v.capacity()) v.emplace_back("x");
    const auto size = v.size();
    CHECK(RiskyMove::copies + RiskyMove::moves == 0);

    RiskyMove::copies_left = 2;
    CHECK_THROWS_AS(v.emplace_back("new"), std::runtime_error);
    RiskyMove::copies_left = -1;
    CHECK_MESSAGE(RiskyMove::moves == 0, "if this move throws in the middle, the old elements are lost. Which function decides between move and copy?");
    REQUIRE(v.size() == size);
    CHECK(v[0].text == "a");
    CHECK(v[1].text == "b");
    CHECK(v[2].text == "c");
    v.emplace_back("new");
    CHECK(v[size].text == "new");
}

TEST_CASE("a new element that can't be created changes nothing") {
    Tracked::reset();
    {
        auto v = numbers(4);
        v.reserve(4);
        while (v.size() < v.capacity()) v.emplace_back(9);
        const auto before = values(v);
        const Tracked extra(7);
        Tracked::copies_left = 0;
        CHECK_THROWS_AS(v.push_back(extra), std::runtime_error);  // while growing
        CHECK(values(v) == before);
        Tracked::copies_left = -1;
        v.reserve(v.capacity() + 1);
        Tracked::copies_left = 0;
        CHECK_THROWS_AS(v.push_back(extra), std::runtime_error);  // with room left
        CHECK(values(v) == before);
        CHECK(Tracked::alive == int(before.size()) + 1);
    }
    CHECK(Tracked::alive == 0);
    CHECK(Tracked::misuse == 0);
}

TEST_CASE("copies are independent") {
    Tracked::reset();
    {
        auto a = numbers(5);
        Tracked::copies = 0;
        Vector<Tracked> b = a;
        CHECK(Tracked::copies == 5);
        REQUIRE(b.size() == 5);
        b[0].value = 77;
        b.emplace_back(6);
        CHECK(values(a) == Ints{0, 1, 2, 3, 4});
        Vector<Tracked> empty;
        Vector<Tracked> c = empty;
        CHECK(c.size() == 0);
        a = b;
        CHECK(values(a) == Ints{77, 1, 2, 3, 4, 6});
        const auto& same = a;
        a = same;
        CHECK(values(a) == Ints{77, 1, 2, 3, 4, 6});
    }
    CHECK(Tracked::alive == 0);
    CHECK(Tracked::misuse == 0);
}

TEST_CASE("a copy that fails leaks nothing, and assignment keeps the old value") {
    Tracked::reset();
    {
        const auto a = numbers(5);
        auto b = numbers(2);
        Tracked::copies_left = 3;
        CHECK_THROWS_AS(Vector<Tracked>{a}, std::runtime_error);
        CHECK_MESSAGE(Tracked::alive == 7, "the copies made before the failure must be destroyed");
        Tracked::copies_left = 3;
        CHECK_THROWS_AS(b = a, std::runtime_error);
        CHECK(values(b) == Ints{0, 1});
    }
    CHECK(Tracked::alive == 0);
    CHECK(Tracked::misuse == 0);
}

TEST_CASE("moving a vector touches no element") {
    CHECK(std::is_nothrow_move_constructible_v<Vector<Tracked>>);
    Tracked::reset();
    {
        auto a = numbers(5);
        auto c = numbers(3);
        const Tracked* data = a.data();
        Tracked::moves = Tracked::copies = 0;
        Vector<Tracked> b = std::move(a);
        CHECK(b.data() == data);
        CHECK(a.size() == 0);
        c = std::move(b);
        CHECK(c.data() == data);
        CHECK(values(c) == Ints{0, 1, 2, 3, 4});
        CHECK(Tracked::moves + Tracked::copies == 0);
        a.emplace_back(1);
        CHECK_MESSAGE(values(a) == Ints{1}, "a moved-from vector is empty, but still usable");
        auto& same = c;
        c = std::move(same);
        CHECK(c.size() <= 5);
    }
    CHECK(Tracked::alive == 0);
    CHECK(Tracked::misuse == 0);
}
