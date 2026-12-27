#include "concept_overloads.hpp"

#include <doctest/doctest.h>

#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace {
// Counts how often two of them are compared.
struct Counted {
    int value;
    static inline int comparisons = 0;
    bool operator<(const Counted& o) const { return ++comparisons, value < o.value; }
    bool operator==(const Counted& o) const { return ++comparisons, value == o.value; }
};

struct ContainsButNoRange {
    bool contains(int) const { return true; }
};
struct OddContains : std::vector<int> {
    using std::vector<int>::vector;
    void contains(int) const {}  // returns nothing, so it is of no use
};
}  // namespace

TEST_CASE("has works for vectors and lists") {
    CHECK(has(std::vector<int>{1, 2, 3}, 3));
    CHECK_FALSE(has(std::vector<int>{1, 2, 3}, 4));
    CHECK(has(std::list<std::string>{"a", "b"}, "b"));
}

TEST_CASE("has works for sets") {
    CHECK(has(std::set<int>{1, 2, 3}, 2));
    CHECK_FALSE(has(std::set<int>{1, 2, 3}, 5));
}

TEST_CASE("has is fast for sets") {
    std::set<Counted> numbers;
    for (int i = 0; i < 1000; ++i) numbers.insert({i});
    Counted::comparisons = 0;
    CHECK(has(numbers, Counted{999}));
    CHECK_MESSAGE(Counted::comparisons < 40,
                  "a set with 1000 elements needs about 11 comparisons, this took " << Counted::comparisons);
}

TEST_CASE("has looks for keys in a map") {
    std::map<std::string, int> ages = {{"Ada", 36}};
    if constexpr (requires { has(ages, std::string("Ada")); } && Lookup<std::map<std::string, int>, std::string>) {
        CHECK(has(ages, std::string("Ada")));
        CHECK_FALSE(has(ages, std::string("Bob")));
    } else {
        FAIL_CHECK("a map can only be searched with its contains function");
    }
}

TEST_CASE("Lookup recognises the right types") {
    CHECK((Lookup<std::set<int>, int>));
    CHECK((Lookup<std::map<int, int>, int>));
    CHECK_FALSE((Lookup<std::vector<int>, int>));
    CHECK_FALSE((Lookup<std::set<int>, std::string>));
    CHECK_FALSE((Lookup<ContainsButNoRange, int>));
    CHECK_FALSE((Lookup<OddContains, int>));
    CHECK(has(OddContains{1, 2}, 2));
}

TEST_CASE("kind_of picks the most precise version") {
    CHECK(kind_of(1) == "signed integer");
    CHECK(kind_of(-5L) == "signed integer");
    CHECK(kind_of(1u) == "integer");
    CHECK(kind_of(true) == "integer");
    CHECK(kind_of(1.5f) == "fraction");
    CHECK(kind_of(std::string("x")) == "something");
    CHECK(kind_of(nullptr) == "something");
}
