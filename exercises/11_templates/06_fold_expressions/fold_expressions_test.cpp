#include "fold_expressions.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>
#include <type_traits>
#include <vector>

namespace {
struct Counting {
    static inline int copies = 0;
    Counting() = default;
    Counting(const Counting&) { ++copies; }
    Counting(Counting&&) noexcept {}
    Counting& operator=(const Counting&) = default;
    Counting& operator=(Counting&&) = default;
};
}  // namespace

TEST_CASE("sum adds numbers of different types") {
    CHECK(sum(1, 2, 3) == 6);
    CHECK(sum(1, 2.5, 3) == 6.5);
    CHECK(sum(-4) == -4);
    CHECK(sum(3'000'000'000LL, 1) == 3'000'000'001LL);
}

TEST_CASE("the sum of nothing is 0") {
    CHECK(sum() == 0);
}

TEST_CASE("is_one_of compares with every option") {
    CHECK(is_one_of(5, 1, 5, 7));
    CHECK(is_one_of(1, 1, 5, 7));
    CHECK(is_one_of(7, 1, 5, 7));
    CHECK_FALSE(is_one_of(6, 1, 5, 7));
    CHECK_FALSE(is_one_of(6));
    CHECK(is_one_of(std::string("no"), "yes", "no"));
}

TEST_CASE("push_all appends in order") {
    std::vector<std::string> list = {"start"};
    std::string name = "named";
    push_all(list, "a", name, std::string("c"));
    CHECK(list == std::vector<std::string>{"start", "a", "named", "c"});
    CHECK_MESSAGE(name == "named", "a variable of the caller must not be moved from");
    push_all(list);
    CHECK(list.size() == 4);
}

TEST_CASE("push_all moves temporaries") {
    std::vector<Counting> list;
    list.reserve(10);
    Counting named;
    Counting::copies = 0;
    push_all(list, Counting(), Counting());
    CHECK(list.size() == 2);
    CHECK_MESSAGE(Counting::copies == 0, "temporaries should be moved, but " << Counting::copies << " were copied");
    push_all(list, named);
    CHECK_MESSAGE(Counting::copies == 1, "a named variable has to be copied, exactly once");
}

TEST_CASE("join puts separators between the values only") {
    CHECK(join(", ", "a", 1, 2.5) == "a, 1, 2.5");
    CHECK(join("-", 'x') == "x");
    CHECK(join("-") == "");
    CHECK(join("", 1, 2, 3) == "123");
    CHECK_MESSAGE(join("-", "", "a", "") == "-a-", "an empty text is a value like any other");
}
