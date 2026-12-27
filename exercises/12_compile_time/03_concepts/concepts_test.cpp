#include "concepts.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <list>
#include <string>
#include <vector>

namespace {
struct Square {
    double side;
    double area() const { return side * side; }
    std::string name() const { return "square"; }
};
struct Tile {  // other return types, but convertible
    int area() const { return 6; }
    const char* name() const { return "tile"; }
};
struct Nameless {
    double area() const { return 1; }
};
struct TextArea {
    std::string area() const { return "big"; }
    std::string name() const { return "text"; }
};
struct NotConst {
    double area() { return 1; }
    std::string name() { return "x"; }
};
struct NoSize {
    using value_type = int;
    const int* begin() const { return nullptr; }
    const int* end() const { return nullptr; }
};

template <typename T>
constexpr bool mean_accepts = requires(const T& x) { mean(x); };
template <typename A, typename B>
constexpr bool larger_accepts = requires(const A& a, const B& b) { larger(a, b); };
}  // namespace

TEST_CASE("Number accepts numbers and nothing else") {
    CHECK(Number<int>);
    CHECK(Number<unsigned long>);
    CHECK(Number<float>);
    CHECK_FALSE(Number<bool>);
    CHECK_FALSE(Number<std::string>);
    CHECK_FALSE(Number<int*>);
}

TEST_CASE("Shape needs an area and a name") {
    CHECK(Shape<Square>);
    CHECK_MESSAGE(Shape<Tile>, "int is convertible to double, const char* to std::string");
    CHECK_FALSE(Shape<int>);
    CHECK_FALSE(Shape<Nameless>);
    CHECK_MESSAGE(!Shape<TextArea>, "an area that is a text is no area");
    CHECK_MESSAGE(!Shape<NotConst>, "area() and name() must work on a const object");
}

TEST_CASE("NumberList accepts containers of numbers") {
    CHECK(NumberList<std::vector<int>>);
    CHECK(NumberList<std::list<double>>);
    CHECK((NumberList<std::array<float, 3>>));
    CHECK_FALSE(NumberList<std::vector<std::string>>);
    CHECK_FALSE(NumberList<std::vector<bool>>);
    CHECK_FALSE(NumberList<int>);
    CHECK_FALSE(NumberList<NoSize>);
}

TEST_CASE("mean calculates the average") {
    CHECK(mean(std::vector<int>{1, 2}) == 1.5);
    CHECK(mean(std::list<double>{0.5, 1.5, 4}) == 2.0);
    CHECK(mean(std::vector<int>{}) == 0.0);
}

TEST_CASE("mean refuses everything else at the call") {
    CHECK(mean_accepts<std::vector<int>>);
    CHECK_FALSE(mean_accepts<std::vector<std::string>>);
    CHECK_FALSE(mean_accepts<int>);
}

TEST_CASE("larger compares shapes") {
    CHECK(larger(Square{2}, Tile{}) == "tile");
    CHECK(larger(Square{3}, Tile{}) == "square");
    CHECK(larger(Tile{}, Square{3}) == "square");
    CHECK_FALSE(larger_accepts<Square, int>);
    CHECK_FALSE(larger_accepts<Nameless, Square>);
}

TEST_CASE("larger prefers the first shape when both are equal") {
    struct Other : Square {
        std::string name() const { return "other"; }
    };
    CHECK(larger(Square{2}, Other{{2}}) == "square");
    CHECK(larger(Other{{2}}, Square{2}) == "other");
}
