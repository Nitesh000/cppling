#include "ray_sphere.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <ostream>

std::ostream& operator<<(std::ostream& out, Vec3 v) { return out << '(' << v.x << ", " << v.y << ", " << v.z << ')'; }

namespace {
#define CHECK_VEC(actual, expected)                                                             \
    do {                                                                                        \
        const Vec3 got_ = (actual), want_ = (expected);                                         \
        const Vec3 diff_ = got_ - want_;                                                        \
        CHECK_MESSAGE(dot(diff_, diff_) < 1e-18, #actual " is ", got_, " but should be ", want_); \
    } while (false)
}  // namespace

TEST_CASE("the cross product is at right angles to both vectors") {
    CHECK_VEC(cross({1, 0, 0}, {0, 1, 0}), (Vec3{0, 0, 1}));
    CHECK_VEC(cross({0, 1, 0}, {1, 0, 0}), (Vec3{0, 0, -1}));
    CHECK_VEC(cross({1, 2, 3}, {4, 5, 6}), (Vec3{-3, 6, -3}));
}

TEST_CASE("normalized keeps the direction and has length 1") {
    CHECK_VEC(normalized({0, 3, 4}), (Vec3{0, 0.6, 0.8}));
    CHECK_VEC(normalized({-0.5, 0, 0}), (Vec3{-1, 0, 0}));
}

TEST_CASE("a ball bounces off the floor") {
    CHECK_VEC(reflect({1, -1, 0}, {0, 1, 0}), (Vec3{1, 1, 0}));
    CHECK_VEC(reflect({0, 0, -5}, {0, 0, 1}), (Vec3{0, 0, 5}));
    CHECK_VEC(reflect({2, 0, 0}, {0, 1, 0}), (Vec3{2, 0, 0}));
}

TEST_CASE("a ray hits the front of a sphere") {
    const auto hit = hit_sphere({{0, 0, 0}, {0, 0, -1}}, {{0, 0, -5}, 1});
    REQUIRE(hit.has_value());
    CHECK(hit->t == doctest::Approx(4));
    CHECK_VEC(hit->point, (Vec3{0, 0, -4}));
    CHECK_VEC(hit->normal, (Vec3{0, 0, 1}));
}

TEST_CASE("the normal has length 1 for every radius") {
    const auto hit = hit_sphere({{10, 0, 0}, {-1, 0, 0}}, {{0, 0, 0}, 4});
    REQUIRE(hit.has_value());
    CHECK_VEC(hit->normal, (Vec3{1, 0, 0}));
}

TEST_CASE("the direction may have any length") {
    const auto hit = hit_sphere({{0, 0, 0}, {0, 0, -2}}, {{0, 0, -5}, 1});
    REQUIRE(hit.has_value());
    CHECK_MESSAGE(hit->t == doctest::Approx(2), "with a direction of length 2, half the t is enough");
    CHECK_VEC(hit->point, (Vec3{0, 0, -4}));
}

TEST_CASE("a ray can miss") {
    CHECK_FALSE(hit_sphere({{0, 2, 0}, {0, 0, -1}}, {{0, 0, -5}, 1}).has_value());
}

TEST_CASE("a sphere behind the ray is not hit") {
    CHECK_FALSE(hit_sphere({{0, 0, 0}, {0, 0, 1}}, {{0, 0, -5}, 1}).has_value());
}

TEST_CASE("from the inside you see the far wall") {
    const auto hit = hit_sphere({{0, 0, 0}, {0, 0, -1}}, {{0, 0, 0}, 3});
    REQUIRE(hit.has_value());
    CHECK(hit->t == doctest::Approx(3));
    CHECK_VEC(hit->normal, (Vec3{0, 0, -1}));
}

TEST_CASE("a ray that starts on the surface doesn't hit its own starting point") {
    CHECK_FALSE(hit_sphere({{0, 0, 1}, {0, 0, 1}}, {{0, 0, 0}, 1}).has_value());
    const auto through = hit_sphere({{0, 0, 1}, {0, 0, -1}}, {{0, 0, 0}, 1});
    REQUIRE(through.has_value());
    CHECK(through->t == doctest::Approx(2));
}
