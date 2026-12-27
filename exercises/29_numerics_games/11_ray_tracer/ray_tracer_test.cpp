#include "ray_tracer.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <ostream>
#include <string>

std::ostream& operator<<(std::ostream& out, Vec3 v) { return out << '(' << v.x << ", " << v.y << ", " << v.z << ')'; }

namespace {
void check_near(Vec3 got, Vec3 want) {
    const Vec3 d = got - want;
    CHECK_MESSAGE(dot(d, d) < 1e-16, "got ", got, " but expected ", want);
}
const Vec3 forward{0, 0, -1};
}  // namespace

TEST_CASE("part 1: an image becomes text") {
    const Image image{2, 1, {{1, 0, 0.5}, {0.1, 0.999, 0.2}}};
    CHECK(to_ppm(image) == "P3\n2 1\n255\n255 0 128\n26 255 51\n");
}

TEST_CASE("part 1: colours that are too bright or too dark are cut off") {
    CHECK(to_ppm({1, 1, {{1.7, -0.3, 1}}}) == "P3\n1 1\n255\n255 0 255\n");
}

TEST_CASE("part 2: the middle pixel looks straight ahead") {
    const Ray ray = camera_ray(1, 1, 3, 3);
    check_near(ray.origin, {0, 0, 0});
    check_near(ray.direction, forward);
}

TEST_CASE("part 2: rays go through the centres of the pixels") {
    check_near(camera_ray(0, 0, 2, 2).direction, normalized({-0.5, 0.5, -1}));
    check_near(camera_ray(1, 1, 2, 2).direction, normalized({0.5, -0.5, -1}));
    check_near(camera_ray(3, 0, 4, 2).direction, normalized({1.5, 0.5, -1}));
}

TEST_CASE("part 3: the nearest sphere wins, whatever the order") {
    Scene scene;
    scene.spheres = {{{0, 0, -10}, 1}, {{0, 0, -5}, 1}, {{0, 0, -20}, 1}};
    const auto hit = closest_hit(scene, {{0, 0, 0}, forward});
    REQUIRE(hit.has_value());
    CHECK(hit->t == doctest::Approx(4));
    check_near(hit->point, {0, 0, -4});
    check_near(hit->normal, {0, 0, 1});
    CHECK_MESSAGE(hit->sphere == &scene.spheres[1], "`sphere` should point to the sphere in the scene");
}

TEST_CASE("part 3: spheres behind the camera and missed spheres don't count") {
    Scene scene;
    scene.spheres = {{{0, 0, 5}, 1}, {{0, 3, -5}, 1}};
    CHECK_FALSE(closest_hit(scene, {{0, 0, 0}, forward}).has_value());
}

TEST_CASE("part 3: from the inside, the far wall is hit") {
    Scene scene;
    scene.spheres = {{{0, 0, 0}, 2, {1, 1, 1}, 0}};
    const auto hit = closest_hit(scene, {{0, 0, 0}, forward});
    REQUIRE(hit.has_value());
    CHECK(hit->t == doctest::Approx(2));
}

TEST_CASE("part 4: the sky goes from white to blue") {
    const Scene empty;
    check_near(trace(empty, {{0, 0, 0}, {0, 1, 0}}, 5), {0.5, 0.7, 1});
    check_near(trace(empty, {{0, 0, 0}, {0, -1, 0}}, 5), {1, 1, 1});
    check_near(trace(empty, {{0, 0, 0}, forward}, 5), {0.75, 0.85, 1});
}

TEST_CASE("part 4: a surface that faces the sun is bright") {
    Scene scene;
    scene.spheres = {{{0, 0, -5}, 1, {1, 0.5, 0}}};
    scene.to_light = {0, 0, 1};
    check_near(trace(scene, {{0, 0, 0}, forward}, 5), {1, 0.5, 0});
    scene.to_light = {0, 0.8, 0.6};
    check_near(trace(scene, {{0, 0, 0}, forward}, 5), {0.64, 0.32, 0});
}

TEST_CASE("part 4: a surface that looks away from the sun is dark, not black") {
    Scene scene;
    scene.spheres = {{{0, 0, -5}, 1, {1, 0.5, 0}}};
    scene.to_light = {0, 0, -1};
    check_near(trace(scene, {{0, 0, 0}, forward}, 5), {0.1, 0.05, 0});
}

TEST_CASE("part 4: another sphere throws a shadow") {
    Scene scene;
    scene.to_light = {0, 0.8, 0.6};
    // The second sphere is on the line from the hit point (0, 0, -4) to the sun.
    scene.spheres = {{{0, 0, -5}, 1, {1, 1, 1}}, {{0, 8, 2}, 1, {1, 1, 1}}};
    check_near(trace(scene, {{0, 0, 0}, forward}, 5), {0.1, 0.1, 0.1});
}

TEST_CASE("part 4: a mirror shows the sky, mixed with its own colour") {
    Scene scene;
    scene.to_light = {0, 0, -1};
    scene.spheres = {{{0, 0, -5}, 1, {1, 0, 0}, 1}};
    check_near(trace(scene, {{0, 0, 0}, forward}, 5), {0.75, 0.85, 1});
    scene.spheres[0].mirror = 0.5;
    check_near(trace(scene, {{0, 0, 0}, forward}, 5), {0.425, 0.425, 0.5});
    check_near(trace(scene, {{0, 0, 0}, forward}, 0), {0.1, 0, 0});
}

TEST_CASE("part 4: two mirrors facing each other come to an end") {
    Scene scene;
    scene.to_light = {0, 1, 0};
    scene.spheres = {{{0, 0, -5}, 1, {1, 1, 1}, 1}, {{0, 0, 5}, 1, {0.5, 0, 0}, 1}};
    // Bounces 2, 1, 0: the last one is on the first sphere again.
    check_near(trace(scene, {{0, 0, 0}, forward}, 2), {0.1, 0.1, 0.1});
    check_near(trace(scene, {{0, 0, 0}, forward}, 1), {0.05, 0, 0});
}

TEST_CASE("part 5: the whole picture") {
    Scene scene;
    scene.to_light = {0, 0, 1};
    scene.spheres = {{{0, 0, -5}, 1, {1, 0, 0}}};
    const Image image = render(scene, 30, 20);
    REQUIRE(image.width == 30);
    REQUIRE(image.height == 20);
    REQUIRE(image.pixels.size() == 600);
    CHECK_MESSAGE(image.at(15, 10).y < 0.01, "the red sphere should be in the middle");
    CHECK(image.at(15, 10).x > 0.9);
    CHECK_MESSAGE(image.at(0, 0).z == doctest::Approx(1), "the sky should be in the corner");
    CHECK_MESSAGE(image.at(0, 0).x < image.at(0, 19).x, "the sky is bluer at the top, so the picture may be upside down");
}
