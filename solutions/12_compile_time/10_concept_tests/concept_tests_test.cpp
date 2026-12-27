// concept_tests: solution

#include "constraints.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <functional>
#include <string>

// One type for each rule of Key. Everything but that one rule is fulfilled.
struct NoCompare {
    int id;
};
template <>
struct std::hash<NoCompare> {
    std::size_t operator()(const NoCompare& n) const { return static_cast<std::size_t>(n.id); }
};

struct NoHash {
    int id;
    bool operator==(const NoHash&) const = default;
};

struct TextHash {
    int id;
    bool operator==(const TextHash&) const = default;
};
template <>
struct std::hash<TextHash> {
    std::string operator()(const TextHash&) const { return "not a number"; }
};

namespace {
struct Position {
    float x, y;
};
using YesNo = bool (*)(const int&);
using Number = int (*)(const int&);
using WantsText = bool (*)(const std::string&);
using Changes = bool (*)(int&);
}  // namespace

TEST_CASE("Key accepts types with == and a hash") {
    CHECK(Key<int>);
    CHECK(Key<std::string>);
}

TEST_CASE("Key refuses types that break one rule") {
    CHECK_FALSE(Key<NoCompare>);
    CHECK_FALSE(Key<NoHash>);
    CHECK_FALSE(Key<TextHash>);
    // Pointers have == and std::hash, so they test only the last rule.
    CHECK_FALSE(Key<int*>);
    CHECK_FALSE(Key<const char*>);
}

TEST_CASE("Filter accepts functions that answer yes or no") {
    CHECK((Filter<YesNo, int>));
    auto lambda = [](int x) { return x > 0; };
    CHECK((Filter<decltype(lambda), int>));
}

TEST_CASE("Filter refuses everything else") {
    // An int is convertible to bool, but the rule says exactly bool.
    CHECK_FALSE((Filter<Number, int>));
    CHECK_FALSE((Filter<WantsText, int>));
    // The value is passed as const, so a filter can't ask for int&.
    CHECK_FALSE((Filter<Changes, int>));
    CHECK_FALSE((Filter<int, int>));
}

TEST_CASE("Packet accepts plain data") {
    CHECK(Packet<int>);
    CHECK(Packet<Position>);
}

TEST_CASE("Packet refuses everything else") {
    CHECK_FALSE(Packet<std::string>);
    CHECK_FALSE(Packet<const int>);
    CHECK_FALSE(Packet<int&>);
    // The compiler doesn't call references trivially copyable, void neither.
}
