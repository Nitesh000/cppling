#include "own_variant.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "tracked.hpp"

namespace {
using V = Variant<int, std::string, double>;

struct Checked {
    Checked() { Tracked::reset(); }
    ~Checked() {
        CHECK_MESSAGE(Tracked::alive == 0, "objects were created but never destroyed, or destroyed more often than created");
        CHECK_MESSAGE(Tracked::misuse == 0, "raw memory was used as if there were an object in it");
    }
};

const std::string long_text = "a text that is too long for the small buffer";

struct Describe {
    std::string operator()(int i) const { return "int " + std::to_string(i); }
    std::string operator()(const std::string& s) const { return "text " + s; }
    std::string operator()(double d) const { return d < 0 ? "negative" : "positive"; }
};
}  // namespace

TEST_CASE("a new variant holds the first type") {
    V v;
    CHECK(v.index() == 0);
    REQUIRE(v.holds<int>());
    CHECK(v.get<int>() == 0);
}

TEST_CASE("the value decides about the type") {
    V a(5), b(long_text), c(2.5);
    CHECK(a.index() == 0);
    CHECK(b.index() == 1);
    CHECK(c.index() == 2);
    REQUIRE(b.holds<std::string>());
    CHECK_FALSE(b.holds<int>());
    CHECK_FALSE(b.holds<double>());
    CHECK(b.get<std::string>() == long_text);
    CHECK(c.get<double>() == 2.5);
    b.get<std::string>() += "!";
    CHECK(b.get<std::string>() == long_text + "!");
}

TEST_CASE("asking for the wrong type") {
    V v(5);
    CHECK_THROWS_AS(v.get<double>(), BadAccess);
    CHECK(v.get_if<double>() == nullptr);
    REQUIRE(v.get_if<int>() != nullptr);
    *v.get_if<int>() = 6;
    CHECK(v.get<int>() == 6);
}

TEST_CASE("only the alternatives are accepted") {
    CHECK(std::is_constructible_v<V, std::string>);
    CHECK_FALSE(std::is_constructible_v<V, std::vector<int>>);
}

TEST_CASE("visit calls the right function") {
    std::vector<V> all;
    all.push_back(V(1));
    all.push_back(V(std::string("hi")));
    all.push_back(V(-1.0));
    std::vector<std::string> seen;
    for (auto& v : all) seen.push_back(v.visit(Describe{}));
    CHECK(seen == std::vector<std::string>{"int 1", "text hi", "negative"});
}

TEST_CASE("visit can change the value, and return nothing") {
    V v(std::string("ab"));
    v.visit([](auto& x) { x += x; });
    REQUIRE(v.holds<std::string>());
    CHECK(v.get<std::string>() == "abab");
}

TEST_CASE("copies are independent") {
    V a(long_text);
    V b = a;
    REQUIRE(b.holds<std::string>());
    b.get<std::string>() = "changed";
    CHECK(a.get<std::string>() == long_text);
    a = b;
    CHECK(a.get<std::string>() == "changed");
    const V& same = a;
    a = same;
    CHECK(a.get<std::string>() == "changed");
}

TEST_CASE("moving works for types that can't be copied") {
    using P = Variant<std::unique_ptr<int>, int>;
    auto p = std::make_unique<int>(5);
    const int* address = p.get();
    P a(std::move(p));
    P b = std::move(a);
    REQUIRE(b.holds<std::unique_ptr<int>>());
    CHECK(b.get<std::unique_ptr<int>>().get() == address);
    REQUIRE_MESSAGE(a.holds<std::unique_ptr<int>>(), "a moved-from variant holds a moved-from value");
    CHECK(a.get<std::unique_ptr<int>>() == nullptr);
    a = std::move(b);
    CHECK(a.get<std::unique_ptr<int>>().get() == address);
}

TEST_CASE("assignment changes the type and destroys the old value") {
    V v(long_text);
    v = 7;
    REQUIRE(v.holds<int>());
    CHECK(v.get<int>() == 7);
    v = long_text;
    CHECK(v.get<std::string>() == long_text);
    v = 1.5;
    CHECK(v.get<double>() == 1.5);
}

TEST_CASE("every object is destroyed exactly once") {
    Checked c;
    Variant<int, Tracked> a(Tracked(5));
    CHECK(Tracked::alive == 1);
    auto b = a;
    CHECK(Tracked::alive == 2);
    auto d = std::move(a);
    CHECK(Tracked::alive == 3);
    REQUIRE(d.holds<Tracked>());
    CHECK(d.get<Tracked>().value == 5);
    b = 3;
    CHECK(Tracked::alive == 2);
    b = d;
    CHECK(Tracked::alive == 3);
    d = Tracked(6);
    CHECK(Tracked::alive == 3);
    CHECK(d.get<Tracked>().value == 6);
}

TEST_CASE("an assignment that fails changes nothing") {
    Checked c;
    Variant<int, Tracked> source(Tracked(5)), target(9), other(Tracked(1));
    const Tracked value(8);
    Tracked::copies_left = 0;
    CHECK_THROWS_AS(target = source, std::runtime_error);
    CHECK_THROWS_AS(target = value, std::runtime_error);
    CHECK_THROWS_AS(other = source, std::runtime_error);
    REQUIRE(target.holds<int>());
    CHECK(target.get<int>() == 9);
    REQUIRE(other.holds<Tracked>());
    CHECK(other.get<Tracked>().value == 1);
}

TEST_CASE("the memory is aligned and not wasted") {
    struct alignas(32) Wide {
        double d = 1;
    };
    Variant<char, Wide> v{Wide{}};
    REQUIRE(v.get_if<Wide>() != nullptr);
    CHECK(reinterpret_cast<std::uintptr_t>(v.get_if<Wide>()) % 32 == 0);
    CHECK(sizeof(Variant<double, int, char>) == 16);
}
