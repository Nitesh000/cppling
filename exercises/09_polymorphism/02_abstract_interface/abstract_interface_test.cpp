#include "abstract_interface.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <numbers>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

using doctest::Approx;

namespace {
// A shape the exercise knows nothing about.
struct Blob : Shape {
    double size;
    explicit Blob(double s) : size(s) {}
    double area() const override { return size; }
    std::string name() const override { return "blob"; }
};

Shapes blobs(const std::vector<double>& sizes) {
    Shapes out;
    for (double s : sizes) out.push_back(std::make_unique<Blob>(s));
    return out;
}
}  // namespace

TEST_CASE("nobody can create a plain Shape") {
    CHECK_MESSAGE(std::is_abstract_v<Shape>, "a function becomes pure virtual with `= 0` in place of its body");
}

TEST_CASE("a circle seen as a shape") {
    const Circle c(2);
    const Shape& s = c;
    CHECK(s.area() == Approx(4 * std::numbers::pi));
    CHECK(s.name() == "circle");
}

TEST_CASE("a rectangle seen as a shape") {
    const Rectangle r(3, 4);
    const Shape& s = r;
    CHECK(s.area() == Approx(12));
    CHECK(s.name() == "rectangle");
}

TEST_CASE("negative sizes are refused, zero is allowed") {
    CHECK_THROWS_AS(Circle(-1), std::invalid_argument);
    CHECK_THROWS_AS(Rectangle(-1, 2), std::invalid_argument);
    CHECK_THROWS_AS(Rectangle(1, -2), std::invalid_argument);
    CHECK_NOTHROW(Circle(0));
    CHECK_NOTHROW(Rectangle(0, 0));
}

TEST_CASE("make_shape creates the right kind") {
    auto c = make_shape("circle", {2});
    REQUIRE(c != nullptr);
    CHECK_MESSAGE(dynamic_cast<const Circle*>(c.get()) != nullptr, "the object should really be a Circle");
    CHECK(c->area() == Approx(4 * std::numbers::pi));
    auto r = make_shape("rectangle", {3, 4});
    REQUIRE(r != nullptr);
    CHECK(dynamic_cast<const Rectangle*>(r.get()) != nullptr);
    CHECK(r->area() == Approx(12));
}

TEST_CASE("make_shape refuses what it doesn't know") {
    CHECK_THROWS_AS(make_shape("dragon", {1}), std::invalid_argument);
    CHECK_THROWS_AS(make_shape("", {}), std::invalid_argument);
    CHECK_THROWS_AS(make_shape("circle", {}), std::invalid_argument);
    CHECK_THROWS_AS(make_shape("circle", {1, 2}), std::invalid_argument);
    CHECK_THROWS_AS(make_shape("rectangle", {1}), std::invalid_argument);
    CHECK_THROWS_AS(make_shape("circle", {-1}), std::invalid_argument);
}

TEST_CASE("total_area works with any shapes") {
    CHECK(total_area({}) == Approx(0));
    CHECK(total_area(blobs({1.5, 2, 3})) == Approx(6.5));
}

TEST_CASE("largest finds the biggest shape") {
    CHECK(largest({}) == nullptr);
    const auto some = blobs({2, 7, 7, 1});
    CHECK_MESSAGE(largest(some) == some[1].get(), "two have the area 7, and the first of them wins");
    const auto flat = blobs({0});
    CHECK_MESSAGE(largest(flat) == flat[0].get(), "a shape without area is still a shape");
}
